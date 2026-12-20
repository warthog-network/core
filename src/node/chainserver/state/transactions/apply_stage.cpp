#include "apply_stage.hpp"
#include "block/header/header_impl.hpp"
#include "block_applier.hpp"
#include "general/hex.hpp"

namespace chainserver {
ApplyStageTransaction::ApplyStageTransaction(const State& s, ChainDBTransaction&& transaction)
    : ccs(s)
    , transaction(std::move(transaction))
    , chainlength(s.chainlength())
{
}

[[nodiscard]] ChainError ApplyStageTransaction::apply_stage_blocks()
{
    assert(!applyResult);
    applyResult = AppendBlocksResult {};
    auto& res { applyResult.value() };
    auto& baseTxIds { rb ? rb->chainTxIds : ccs.chainstate.txids() };
    chainserver::BlockApplier ba { ccs.db, ccs.stage, baseTxIds};
    Error err(0);
    NonzeroHeight h = (chainlength + 1).nonzero_assert();
    for (; h <= ccs.stage.length(); ++h) {
        auto historyId { ccs.db.next_history_id() };
        StateId64 stateId { ccs.db.next_id() };
        auto hash { ccs.stage.hash_at(h) };
        auto p = ccs.db.get_block(hash);
        if (!p) {
            throw std::runtime_error("Bug at line " + std::to_string(__LINE__)
                + ". Cannot get block with hash " + serialize_hex(hash)
                + " at height " + std::to_string(h) + " from database.");
        }
        auto [blockId, block] = *p;
        assert(block.height == h);

        try {
            auto apiBlock { ba.apply_block(block, hash, blockId) };
            apiBlocks.push_back(std::move(apiBlock));
        } catch (Error e) {
            save_failed_block("stage", block, e);
            err = e;
            goto end;
        }
        res.newHistoryOffsets.push_back(historyId);
        res.stateOffsets.push_back(stateId);
        chainlength = h;
    }
    assert((ccs.stage.length() + 1).nonzero_assert() == h);
end:
    res.newTxIds = ba.move_new_txids();
    res.freeBalanceUpdates = ba.move_free_balance_updates();
    return { err, h };
}

void ApplyStageTransaction::consider_rollback(Height shrinkLength)
{
    assert(!rb);
    assert(shrinkLength <= ccs.chainlength());
    if (shrinkLength < ccs.chainlength()) {
        rb = ccs.rollback(shrinkLength, "resolve fork");
        chainlength = rb->shrink.length;
    }
    assert(chainlength == shrinkLength);
}

auto ApplyStageTransaction::commit(State& cs) && -> commit_t
{
    assert(!commited);
    assert(applyResult);
    commited = true;

    auto result { rb ? cs.commit_fork(std::move(*rb), std::move(*applyResult))
                     : cs.commit_append(std::move(*applyResult)) };
    transaction.commit();
    return {
        .update { std::move(result) },
        .appendedBlocks = std::move(apiBlocks)
    };
}
}
