#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>
#include <vector>

namespace rej {

// Fixed-size blocks with constant-time allocate and free, in any order.
// Hands out raw memory: the caller constructs and destroys objects.
// Not thread-safe.
class PoolAllocator {
public:
    // alignment must be a power of two.
    PoolAllocator(std::size_t block_size, std::size_t block_count,
                  std::size_t alignment = alignof(std::max_align_t))
        : count_(block_count), alignment_(alignment) {
        constexpr auto max = std::numeric_limits<std::size_t>::max();
        if (block_size == 0 || block_count == 0 || alignment == 0 ||
            (alignment & (alignment - 1)) != 0 || block_size > max - (alignment - 1))
            throw std::invalid_argument("PoolAllocator: bad size, count or alignment");
        stride_ = (block_size + alignment - 1) & ~(alignment - 1);
        if (block_count > max / stride_)
            throw std::invalid_argument("PoolAllocator: pool too large");

        used_.assign(count_, false);
        free_.reserve(count_);
        for (std::size_t i = count_; i > 0; --i) free_.push_back(i - 1);
        buffer_ = static_cast<std::byte*>(
            ::operator new(stride_ * count_, std::align_val_t{alignment_}));
    }

    ~PoolAllocator() { ::operator delete(buffer_, std::align_val_t{alignment_}); }

    PoolAllocator(const PoolAllocator&) = delete;
    PoolAllocator& operator=(const PoolAllocator&) = delete;

    // Returns nullptr when the pool is full.
    void* allocate() {
        if (free_.empty()) return nullptr;
        const std::size_t index = free_.back();
        free_.pop_back();
        used_[index] = true;
        return buffer_ + index * stride_;
    }

    // Returns false for foreign pointers and double frees.
    bool deallocate(void* pointer) {
        const auto address = reinterpret_cast<std::uintptr_t>(pointer);
        const auto base = reinterpret_cast<std::uintptr_t>(buffer_);
        if (address < base || address - base >= stride_ * count_) return false;
        const std::size_t offset = address - base;
        if (offset % stride_ != 0 || !used_[offset / stride_]) return false;
        used_[offset / stride_] = false;
        free_.push_back(offset / stride_); // capacity was reserved, never reallocates
        return true;
    }

    std::size_t capacity() const { return count_; }
    std::size_t available() const { return free_.size(); }

private:
    std::byte* buffer_ = nullptr;
    std::size_t count_;
    std::size_t alignment_;
    std::size_t stride_ = 0;
    std::vector<std::size_t> free_;
    std::vector<bool> used_;
};

} // namespace rej
