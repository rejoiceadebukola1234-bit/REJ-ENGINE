#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

namespace rej {

// Bump allocator for per-frame data: allocate, then reset() everything at once.
// It never runs destructors, so store only trivially destructible objects.
// Not thread-safe.
class LinearAllocator {
public:
    explicit LinearAllocator(std::size_t capacity)
        : buffer_(std::make_unique<std::byte[]>(capacity)), capacity_(capacity) {}

    // alignment must be a power of two. Returns nullptr when out of space.
    void* allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) {
        if (alignment == 0 || (alignment & (alignment - 1)) != 0) return nullptr;
        const auto base = reinterpret_cast<std::uintptr_t>(buffer_.get());
        const std::size_t padding = (alignment - (base + used_) % alignment) % alignment;
        const std::size_t free = capacity_ - used_;
        if (padding > free || size > free - padding) return nullptr;
        void* result = buffer_.get() + used_ + padding;
        used_ += padding + size;
        return result;
    }

    void reset() { used_ = 0; }
    std::size_t used() const { return used_; }
    std::size_t capacity() const { return capacity_; }

private:
    std::unique_ptr<std::byte[]> buffer_;
    std::size_t capacity_;
    std::size_t used_ = 0;
};

} // namespace rej
