#pragma once
#include "block/header/view.hpp"
#include "general/errors.hpp"
#include <compare>
#include <cstddef>
#include <iterator>
#include <span>

class HeaderViewSpan {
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
        friend class HeaderViewSpan;
        static constexpr difference_type stride { static_cast<difference_type>(HeaderView::bytesize) };
        explicit const_iterator(const uint8_t* ptr)
            : ptr_(ptr)
        {
        }
        const uint8_t* ptr_ = nullptr;
    };

    HeaderViewSpan() = default;
    explicit HeaderViewSpan(std::span<const uint8_t> bytes)
        : bytes_(bytes)
    {
        if (bytes_.size() % HeaderView::bytesize != 0)
            throw Error(EINV_HEADERVEC);
    }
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

private:
    std::span<const uint8_t> bytes_;
};
