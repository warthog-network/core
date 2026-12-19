#pragma once
#include "block/chain/pin.hpp"
#include "block/header/header.hpp"
#include "general/errors.hpp"
#include "general/fwd.hpp"
#include <cstddef>
#include <iterator>
#include <span>
#include <vector>

class Worksum;
class Writer;
class Headerchain;

class HeaderSpanBase {
public:
    class const_iterator {
    public:
        using value_type = HeaderView;
        using difference_type = std::ptrdiff_t;
        using iterator_category = std::random_access_iterator_tag;
        using iterator_concept = std::random_access_iterator_tag;

        const_iterator() = default;
        HeaderView operator*() const { return HeaderView(ptr_); }
        HeaderView operator[](difference_type n) const
        {
            return HeaderView(ptr_ + n * stride);
        }
        const_iterator& operator++()
        {
            ptr_ += stride;
            return *this;
        }
        const_iterator operator++(int)
        {
            auto tmp { *this };
            ++(*this);
            return tmp;
        }
        const_iterator& operator--()
        {
            ptr_ -= stride;
            return *this;
        }
        const_iterator operator--(int)
        {
            auto tmp { *this };
            --(*this);
            return tmp;
        }
        const_iterator& operator+=(difference_type n)
        {
            ptr_ += n * stride;
            return *this;
        }
        const_iterator& operator-=(difference_type n)
        {
            ptr_ -= n * stride;
            return *this;
        }
        friend const_iterator operator+(const_iterator it, difference_type n)
        {
            return it += n;
        }
        friend const_iterator operator+(difference_type n, const_iterator it)
        {
            return it += n;
        }
        friend const_iterator operator-(const_iterator it, difference_type n)
        {
            return it -= n;
        }
        friend difference_type operator-(const const_iterator& a, const const_iterator& b)
        {
            if (a.ptr_ == b.ptr_)
                return 0;
            return (a.ptr_ - b.ptr_) / stride;
        }
        bool operator==(const const_iterator&) const = default;
        auto operator<=>(const const_iterator&) const = default;

    private:
        friend class HeaderSpanBase;
        static constexpr difference_type stride { static_cast<difference_type>(HeaderView::bytesize) };
        explicit const_iterator(const uint8_t* ptr)
            : ptr_(ptr)
        {
        }
        const uint8_t* ptr_ = nullptr;
    };

    size_t size() const { return bytes_.size() / HeaderView::bytesize; }
    bool empty() const { return bytes_.empty(); }
    HeaderView operator[](size_t index) const
    {
        assert(index < size());
        return HeaderView(bytes_.data() + index * HeaderView::bytesize);
    }
    const_iterator begin() const { return const_iterator(bytes_.data()); }
    const_iterator end() const
    {
        return const_iterator(bytes_.empty() ? bytes_.data() : bytes_.data() + bytes_.size());
    }
    std::span<const uint8_t> bytes() const { return bytes_; }

protected:
    HeaderSpanBase tail(size_t offset) const
    {
        return HeaderSpanBase { bytes_.subspan(offset * HeaderView::bytesize) };
    }
    static HeaderSpanBase from_bytes_throw(std::span<const uint8_t> bytes, Error e)
    {
        if (bytes.size() % HeaderView::bytesize != 0)
            throw e;
        return HeaderSpanBase(bytes);
    }

private:
    HeaderSpanBase(std::span<const uint8_t> bytes)
        : bytes_(bytes)
    {
    }

private:
    std::span<const uint8_t> bytes_;
};

class HeaderSpan : public HeaderSpanBase {
public:
    HeaderSpan(std::span<const uint8_t> bytes)
        : HeaderSpanBase(from_bytes_throw(bytes, EINV_HEADERVEC))
    {
    }
};

class GridSpan : public HeaderSpanBase {
private:
    GridSpan(HeaderSpanBase h)
        : HeaderSpanBase(h)
    {
    }

public:
    GridSpan(std::span<const uint8_t> bytes)
        : GridSpan(from_bytes_throw(bytes, EINV_GRID))
    {
    }
    GridSpan tail(size_t offset) const
    {
        return GridSpan { HeaderSpanBase::tail(offset) };
    }
};

class HeadervecBase {
public:
    void shrink(size_t elements)
    {
        size_t newsize = elements * 80;
        assert(newsize <= bytes_.size());
        bytes_.resize(newsize);
    }
    void clear() { bytes_.clear(); }
    size_t size() const { return bytes_.size() / 80; }
    inline HeaderView operator[](size_t i) const
    {
        auto pos = bytes_.data() + i * 80;
        assert(bytes_.size() >= (i + 1) * 80);
        return HeaderView(pos);
    }
    bool operator==(const HeadervecBase& b) const { return bytes_ == b.bytes_; }
    size_t byte_size() const
    {
        return bytes_.size();
    }
    const auto& bytes() const { return bytes_; }

    friend auto&& operator<<(RawSerializer auto&& s, const HeadervecBase& hv)
    {
        return FWD(s << hv.bytes_);
    };
    const std::vector<uint8_t>& raw() const { return bytes_; }

protected:
    HeadervecBase() = default;
    void assign_nocheck(std::span<const uint8_t> s)
    {
        assert((s.size() % 80) == 0);
        bytes_.assign(s.begin(), s.end());
    }
    void append_raw(HeaderView hv)
    {
        bytes_.insert(bytes_.end(), hv.data(), hv.data() + 80);
    }
    void append_raw(HeaderSpan s)
    {
        bytes_.insert(bytes_.end(), s.bytes().begin(), s.bytes().end());
    }

    std::vector<uint8_t> bytes_;
};

class Headervec : public HeadervecBase {
public:
    Headervec() = default;
    void append(HeaderView hv) { append_raw(hv); }
};

class HeaderBatch : public HeadervecBase {
public:
    HeaderBatch() = default;
    HeaderBatch(const HeaderBatch&) = default;
    HeaderBatch(HeaderBatch&&) noexcept = default;
    HeaderBatch& operator=(const HeaderBatch&) = default;
    HeaderBatch& operator=(HeaderBatch&&) noexcept = default;

    operator HeaderSpan() const { return HeaderSpan(bytes()); }
    explicit HeaderBatch(HeaderSpan s)
    {
        assign(s);
    }
    explicit HeaderBatch(std::vector<uint8_t>&& b)
    {
        check_bytesize_throw(b.size());
        bytes_ = std::move(b);
    }
    void assign(HeaderSpan s)
    {
        check_max_elements_throw(s.size());
        assign_nocheck(s.bytes());
    }
    void append(HeaderView hv)
    {
        check_max_elements_throw(size() + 1);
        append_raw(hv);
    }
    void append(HeaderSpan s)
    {
        check_max_elements_throw(s.size() + size());
        append_raw(s.bytes());
    }
    const uint8_t* data() const { return bytes_.data(); }
    std::optional<HeaderView> get_header(size_t id) const
    {
        size_t offset = id * 80;
        if (bytes_.size() < offset + 80)
            return {};
        return HeaderView { bytes_.data() + offset };
    }
    HeaderView last() const
    {
        assert(bytes_.size() >= 80);
        return HeaderView(bytes_.data() + bytes_.size() - 80);
    }
    HeaderView back() const { return last(); }
    bool complete() const { return size() == HEADERBATCHSIZE; }
    Worksum worksum(Height offset, uint32_t maxElements = HEADERBATCHSIZE) const;
    bool valid_inner_links();

private:
    static void check_max_elements_throw(size_t n)
    {
        if (n > HEADERBATCHSIZE)
            throw Error(EBATCHSIZE);
    }
    static void check_bytesize_throw(size_t bytes)
    {
        if (bytes % HeaderView::bytesize)
            throw Error(EINV_HEADERVEC);
        check_max_elements_throw(bytes / HeaderView::bytesize);
    }
};

class HeaderOffsetSpan {
    struct HeightHeader : public HeaderView {
        const NonzeroHeight height;
        HeightHeader(HeaderView hv, NonzeroHeight h)
            : HeaderView(hv)
            , height(h)
        {
        }
    };
    struct Sentinel {
        const size_t numElements;
    };
    struct Iterator {
        Iterator(const HeaderOffsetSpan& b, size_t i)
            : b(b)
            , index(i)
        {
        }
        const HeaderOffsetSpan& b;
        uint32_t index;
        void operator++()
        {
            index += 1;
        }
        HeightHeader operator*() const
        {
            return { b.batch.get_header(index).value(),
                (b.batchOffset + index + 1).nonzero_assert() };
        }
        bool operator!=(Sentinel s)
        {
            return index != s.numElements;
        }
    };

    HeaderOffsetSpan(const HeaderOffsetSpan& hr, Height begin)
        : batchOffset(hr.batchOffset)
        , batch(hr.batch)
    {
        assert(begin >= begin_height());
        extraOffset = begin - begin_height();
    }

public:
    HeaderOffsetSpan tail(Height begin)
    {
        return { *this, begin };
    }
    HeaderOffsetSpan(Batchslot s, const HeaderBatch& b)
        : batchOffset(s.offset())
        , batch(b)
    {
    }
    auto begin() const
    {
        return Iterator(*this, extraOffset);
    }
    auto end() const
    {
        return Sentinel { batch.size() };
    }
    NonzeroHeight begin_height() const
    {
        return (offset() + 1).nonzero_assert();
    }
    NonzeroHeight end_height() const
    {
        return (batchOffset + (1 + uint32_t(batch.size()))).nonzero_assert();
    }

    auto at(NonzeroHeight h) const
    {
        if (h < begin_height() + extraOffset || h >= end_height())
            throw std::range_error("Invalid height " + std::to_string(h.value()) + " index in HeaderRange.");
        return batch[h - begin_height()];
    }
    Height offset() const { return batchOffset + extraOffset; }

private:
    const Height batchOffset;
    uint32_t extraOffset { 0 };
    const HeaderBatch& batch;
};

// requested skip amount for a peer that holds prefixCount headers
size_t grid_tail_skip(size_t prefixCount);
// first grid index sent for a requested tailSkip
size_t grid_tail_start(size_t tailSkip, size_t size);

class GridHeaders : public Headervec {
public:
    GridHeaders() = default;
    GridHeaders(GridSpan s);
    GridHeaders(const Headerchain&, Batchslot begin);
};

class GridDelta : public GridHeaders {
public:
    using GridHeaders::GridHeaders;
};

class Grid {
public:
    Grid(std::span<const Header> prefix, GridSpan headers);
    Grid(std::span<const Header> prefix, GridSpan received, size_t totalSize);
    Grid(std::span<const Header> prefix, Reader& r);
    Grid(std::span<const Header> prefix, const Headerchain&);
    void serialize(RawSerializer auto& s) const
    {
        const size_t N = std::min(size(), prefix_.size());
        for (const auto& header : prefix_.first(N))
            s << header;
        s << surplus_;
    }
    friend bool operator==(const Grid& a, const Grid& b)
    {
        return a.prefix_.data() == b.prefix_.data()
            && a.prefix_.size() == b.prefix_.size()
            && a.size_ == b.size_
            && a.surplus_ == b.surplus_;
    }

    class const_iterator {
    public:
        using value_type = HeaderView;
        using difference_type = std::ptrdiff_t;
        using iterator_category = std::forward_iterator_tag;
        HeaderView operator*() const { return (*grid_)[index_]; }
        const_iterator& operator++()
        {
            ++index_;
            return *this;
        }
        bool operator==(const const_iterator&) const = default;

    private:
        friend class Grid;
        const_iterator(const Grid* grid, size_t index)
            : grid_(grid)
            , index_(index)
        {
        }
        const Grid* grid_ = nullptr;
        size_t index_ = 0;
    };

    const_iterator begin() const { return const_iterator(this, 0); }
    const_iterator end() const { return const_iterator(this, size_); }
    HeaderView operator[](size_t index) const;
    HeaderView operator[](Batchslot s) const { return (*this)[s.index()]; }
    size_t size() const { return size_; }
    size_t byte_size() const { return size_ * HeaderView::bytesize; }
    Batchslot slot_begin() const { return Batchslot(0); }
    Batchslot slot_end() const { return Batchslot(size_); }
    std::optional<HeaderView> get_header(size_t id) const
    {
        if (id >= size_)
            return {};
        return (*this)[id];
    }
    HeaderView first() const
    {
        assert(size_ > 0);
        return (*this)[0];
    }
    HeaderView last() const
    {
        assert(size_ > 0);
        return (*this)[size_ - 1];
    }
    HeaderView back() const { return last(); }
    [[nodiscard]] std::optional<ChainPin> back_pin() const
    {
        if (size_ > 0) {
            return ChainPin { slot_end().offset(), last() };
        }
        return {};
    }
    bool valid_checkpoint() const;
    void append(const GridDelta& delta);
    void shrink(size_t elements);
    void clear()
    {
        size_ = 0;
        surplus_.clear();
    }

private:
    Grid(std::span<const Header> prefix, GridSpan received, size_t start, size_t totalSize);
    std::span<const Header> prefix_;
    size_t size_ { 0 };
    GridHeaders surplus_;
};
