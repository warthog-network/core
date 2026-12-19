#include "batch.hpp"
#include "block/chain/header_chain.hpp"
#include "block/header/header_impl.hpp"
#include "general/is_testnet.hpp"
#include "general/writer.hpp"
#include <algorithm>
#include <cstring>

Worksum HeaderBatch::worksum(const Height offset, uint32_t maxElements) const
{ // OK
    const uint32_t s = std::min((uint32_t)size(), maxElements);
    if (s == 0)
        return {};
    uint32_t rel_upper { s - 1 };
    Worksum sum;
    bool complete = false;
    while (!complete) {
        NonzeroHeight h { (offset + 1 + rel_upper).nonzero_assert() };
        auto header = get_header(rel_upper);
        assert(header);
        Worksum w(header->target(h, is_testnet()));
        static_assert(::retarget_floor(JANUSV1RETARGETSTART) == JANUSV1RETARGETSTART); // this is required for this factor computation to be correct
        Height rf = (offset + rel_upper).retarget_floor();
        uint32_t factor;
        if (rf == Height(1)) {
            complete = true;
            factor = rel_upper + 1;
        } else {
            if (rf <= offset) {
                complete = true;
                factor = rel_upper + 1;
            } else {
                uint32_t rel_lower = rf - (offset + 1);
                factor = rel_upper - rel_lower;
                assert(factor > 0);
                rel_upper = rel_lower;
            }
        }
        w *= factor;
        sum += w;
    }
    return sum;
}

bool HeaderBatch::valid_inner_links()
{
    if (size() <= 1)
        return true;
    const size_t N = size();
    size_t i = 0;
    for (i = 1; i < N; ++i) {
        if (operator[](i - 1).hash() != operator[](i).prevhash())
            return false;
    }
    return true;
}

GridHeaders::GridHeaders(GridSpan s)
{
    assign_nocheck(s.bytes());
}

GridHeaders::GridHeaders(const Headerchain& hc, Batchslot begin)
{
    for (size_t i = begin.index(); i < hc.complete_batches().size(); ++i) {
        auto& sb { hc.complete_batches()[i] };
        append(sb.getBatch().last());
    }
}

Grid::Grid(std::span<const Header> prefix, GridSpan headers)
    : Grid(prefix, headers, 0, headers.size())
{
}

Grid::Grid(std::span<const Header> prefix, GridSpan received, size_t totalSize)
    : Grid(prefix, received, grid_tail_start(grid_tail_skip(prefix.size()), totalSize), totalSize)
{
}

Grid::Grid(std::span<const Header> prefix, GridSpan received, size_t start, size_t size)
    : prefix_(prefix)
    , size_(size)
{
    const size_t overlapEnd = std::min(size, prefix_.size());
    if (start > overlapEnd || received.size() != size - start)
        throw Error(EGRIDCOUNT);

    // Validate received headers that overlap our hard-coded grid prefix.
    // Full grids compare the entire overlap. Tail grids compare only the
    // anchor header, or nothing when the prefix or grid is empty.
    // The anchor is enough because each header commits to its parent through
    // prevhash, so a matching anchor implies the whole prefix below it matches.
    for (size_t i = 0; i < overlapEnd - start; ++i) {
        if (received[i] != prefix_[start + i])
            throw Error(EGRIDPREFIX);
    }

    // Save the received headers that extend beyond our prefix.
    if (size > prefix_.size())
        surplus_ = received.tail(prefix_.size() - start);
}

size_t grid_tail_skip(size_t prefixCount)
{
    return prefixCount == 0 ? 0 : prefixCount - 1;
}

size_t grid_tail_start(size_t tailSkip, size_t size)
{
    if (size == 0)
        return 0;
    return std::min(tailSkip, size - 1);
}

Grid::Grid(std::span<const Header> prefix, Reader& r)
    : Grid(prefix, GridSpan(r.span_4()))
{
}

Grid::Grid(std::span<const Header> prefix, const Headerchain& hc)
    : prefix_(prefix)
{
    const auto& batches = hc.complete_batches();
    const size_t N1 = std::min(batches.size(), prefix_.size());
    for (size_t i = 0; i < N1; ++i) {
        if (batches[i].getBatch().last() != prefix_[i])
            throw Error(EGRIDPREFIX);
    }
    if (batches.size() > prefix_.size()) {
        for (const auto& batch : std::span(batches).subspan(prefix_.size())) {
            surplus_.append(batch.getBatch().last());
        }
    }
    size_ = batches.size();
}

HeaderView Grid::operator[](size_t index) const
{
    if (!(index < size()))
        throw std::out_of_range(std::format("Grid has size {}. Cannot access index {}", size(), index));
    if (index < prefix_.size())
        return HeaderView(prefix_[index].data());
    return surplus_[index - prefix_.size()];
}

void Grid::append(const GridDelta& delta)
{
    if (delta.size() == 0)
        return;
    const size_t firstSlot = size_;
    const size_t endSlot = firstSlot + delta.size();
    const size_t prefixEnd = std::min(endSlot, prefix_.size());
    for (size_t slot = firstSlot; slot < prefixEnd; ++slot) {
        const size_t deltaIndex = slot - firstSlot;
        if (delta[deltaIndex] != prefix_[slot])
            throw Error(EGRIDPREFIX);
    }
    if (endSlot > prefix_.size()) {
        const size_t skip = firstSlot < prefix_.size() ? prefix_.size() - firstSlot : 0;
        assert(skip <= delta.size());
        for (size_t i = skip; i < delta.size(); ++i)
            surplus_.append(delta[i]);
    }
    size_ = endSlot;
}

void Grid::shrink(size_t elements)
{
    assert(elements <= size_);
    size_ = elements;
    if (elements <= prefix_.size())
        surplus_.clear();
    else
        surplus_.shrink(elements - prefix_.size());
}

bool Grid::valid_checkpoint() const
{
    auto cp = GridPin::checkpoint();
    return is_testnet() || (!cp)
        || (cp->slot < slot_end() && cp->finalHeader == operator[](cp->slot));
}
