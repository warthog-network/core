#pragma once
#include "block/chain/header_chain.hpp"
#include "block/chain/state.hpp"
#include "communication/messages.hpp"
#include "eventloop/types/conref_declaration.hpp"

#include <chrono>
#include <memory>
struct IsRequest {
    static constexpr auto expiry_time = std::chrono::seconds(30);
    bool isActiveRequest = true;
    bool isLoadtest = false;
    void unref_active_requests(size_t& activeRequests)
    {
        if (isActiveRequest) {
            assert(activeRequests > 0);
            activeRequests -= 1;
            isActiveRequest = false;
        }
    }
};

struct Proberequest : public ProbereqMsg, public IsRequest {
    bool deprecated = false; // if deprecated expires close connection

    std::shared_ptr<Descripted> descripted;
    Proberequest(std::shared_ptr<Descripted> dsc, NonzeroHeight height)
        : ProbereqMsg(dsc->descriptor, height)
        , descripted(std::move(dsc))
    {
        assert(descripted->chain_length() >= height);
    }
};

struct AwaitInit {
};
struct BlockRequest : public BlockreqMsg, public IsRequest {
    static constexpr const char name[] { "Block  Request" };
    BlockRequest(std::shared_ptr<Descripted> pdescripted,
        BlockRange range)
        : BlockreqMsg(DescriptedBlockRange { pdescripted->descriptor, range })
        , descripted(std::move(pdescripted))
    {
    }
    BlockRequest(std::shared_ptr<Descripted> pdescripted,
        BlockRange range,
        Hash upperHash)
        : BlockreqMsg(DescriptedBlockRange { pdescripted->descriptor, range })
        , descripted(std::move(pdescripted))
        , upperHash(std::move(upperHash))
    {
    }
    std::shared_ptr<Descripted> descripted;
    std::optional<Hash> upperHash; // nullopt for loadtest
};

struct HeaderRequest : public BatchreqMsg, public IsRequest {
    static constexpr const char name[] { "Header Request" };
    uint16_t minReturn = 0;
    uint16_t max_return() { return BatchreqMsg::selector().length; }
    using Pindata = Headerchain::pin_t;
    std::shared_ptr<Descripted> descripted;
    HeaderBatch prefix;
    using extra_t = std::variant<Header, Worksum>;
    extra_t extra;

    bool is_partial_request()
    {
        return std::holds_alternative<Worksum>(extra);
    }
    HeaderRequest(std::shared_ptr<Descripted> pdescripted,
        const Pindata& pinnedChain,
        HeaderRange range,  extra_t e)
        : BatchreqMsg { HeaderBatchSelector { pdescripted->descriptor, range.first(), uint16_t(range.length()) } }
        , minReturn(range.length())
        , descripted(std::move(pdescripted))
        , extra(e)
    {
        static_assert(HEADERBATCHSIZE < std::numeric_limits<uint16_t>::max());
        if (is_partial_request())
            assert(range.length() < HEADERBATCHSIZE);
        else
            assert(range.length()  <= HEADERBATCHSIZE);

        assert(pinnedChain.data);
        assert(pinnedChain->length() + 1 >= range.first());

        // assign prefix
        Batchslot bs(range.first());
        const HeaderBatch* b = (*pinnedChain)[bs];
        assert(b);
        const size_t offset = range.first().value() - bs.lower().value();
        prefix.assign(HeaderSpan({b->data(), offset * HeaderView::bytesize}));

        bool isUpper = Batchslot(range.last()).upper() == range.last();
        assert(isUpper != is_partial_request());
    }

    HeaderRequest(std::shared_ptr<Descripted> pdescripted,
        Batchslot slot, uint16_t minElements, Worksum ws)
        : BatchreqMsg { HeaderBatchSelector { pdescripted->descriptor, slot.lower(), HEADERBATCHSIZE } }
        , minReturn(minElements)
        , descripted(std::move(pdescripted))
        , extra(ws)
    {
    }
    HeaderRequest(std::shared_ptr<Descripted> pdescripted, Batchslot slot, HeaderView h)
        : BatchreqMsg { HeaderBatchSelector { pdescripted->descriptor, slot.lower(), HEADERBATCHSIZE } }
        , minReturn(HEADERBATCHSIZE)
        , descripted(std::move(pdescripted))
        , extra(Header(h))
    {
    }
};

struct RequestType {
private:
    template <typename T>
    struct Wrapper {
        using type = T;
        bool operator==(const Wrapper<T>&) const = default;
        static const char* name()
        {
            return T::name;
        }
    };

public:
    template <typename... R>
    using variant_wrapper = std::variant<Wrapper<R>...>;
    using variant_t = variant_wrapper<HeaderRequest, BlockRequest>;

    template <typename R>
    bool is() const
    {
        return std::holds_alternative<Wrapper<R>>(variant);
    }

    template <typename T>
    static RequestType make()
    {
        return { Wrapper<T> {} };
    }

    auto visit(auto visitor) const
    {
        return std::visit(visitor, variant);
    }

    const char* name() const
    {
        return visit([](auto t) { return t.name(); });
    }

private:
    RequestType(auto a)
        : variant(std::move(a))
    {
    }
    variant_t variant;
};

using Request = std::variant<BlockRequest, HeaderRequest, Proberequest>;
