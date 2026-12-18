#include "batch.hpp"
#include "block/chain/header_chain.hpp"
#include "block/header/header_impl.hpp"
#include "general/is_testnet.hpp"
#include "general/writer.hpp"
#include <algorithm>
#include <cstring>

namespace {
HeaderViewSpan header_span_from_reader(Reader& r)
{
    auto bytes = r.span_4();
    if (bytes.size() % HeaderView::bytesize != 0)
        throw Error(EINV_GRID);
    return HeaderViewSpan(bytes);
}

auto last_element_vector(const Headerchain& hc, Batchslot begin)
{
    std::vector<HeaderView> v;
    v.reserve(hc.complete_batches().size());
    for (size_t i = begin.index(); i < hc.complete_batches().size(); ++i) {
        auto& sb { hc.complete_batches()[i] };
        v.push_back(sb.getBatch().last());
    }
    return v;
}
}

Headervec::Headervec(const std::vector<HeaderView>& v)
{
    bytes.resize(80 * v.size());
    for (size_t i = 0; i < v.size(); ++i) {
        memcpy(bytes.data() + 80 * i, v[i].data(), v[i].size());
    }
}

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

GridDelta::GridDelta(std::span<const uint8_t> s)
{
    if (s.size() % HeaderView::bytesize != 0)
        throw Error(EINV_GRID);
    bytes.assign(s.begin(), s.end());
}

GridDelta::GridDelta(const Headerchain& hc, Batchslot begin)
    : Headervec(last_element_vector(hc, begin))
{
}

Writer& operator<<(Writer& w, const GridDelta& g)
{
    return w << g.raw();
}

Grid::Grid(HeaderViewSpan headers, std::span<const Header> prefix)
    : prefix_(prefix)
{
    const size_t totalSize = headers.size();
    const size_t prefixCount = std::min(totalSize, prefix_.size());
    for (size_t i = 0; i < prefixCount; ++i) {
        if (headers[i] != prefix_[i])
            throw Error(EINV_GRID);
    }
    if (totalSize > prefix_.size()) {
        const auto surplusBytes = headers.bytes().subspan(
            prefix_.size() * HeaderView::bytesize);
        surplus_.assign(surplusBytes.data(), surplusBytes.data() + surplusBytes.size());
    }
    size_ = totalSize;
}

Grid::Grid(Reader& r, std::span<const Header> prefix)
    : Grid(header_span_from_reader(r), prefix)
{
}

Grid::Grid(const Headerchain& hc, std::span<const Header> prefix)
    : prefix_(prefix)
{
    const auto& batches = hc.complete_batches();
    const size_t N1 = std::min(batches.size(), prefix_.size());
    for (size_t i = 0; i < N1; ++i) {
        if (batches[i].getBatch().last() != prefix_[i])
            throw Error(EINV_GRID);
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
            throw Error(EINV_GRID);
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

Writer& operator<<(Writer& w, const Grid& g)
{
    const size_t N = std::min(g.size(), g.prefix_.size());
    for (const auto& header : g.prefix_.first(N))
        w << header;
    return w << g.surplus_;
}
