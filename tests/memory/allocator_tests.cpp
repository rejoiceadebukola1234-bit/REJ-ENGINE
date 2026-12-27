#include "check.hpp"
#include "rej/memory/allocator.hpp"

#include <limits>

int main() {
    rej::LinearAllocator a(256);

    CHECK(a.allocate(1, 1) != nullptr);
    void* p = a.allocate(16, 16);
    CHECK(p != nullptr && reinterpret_cast<std::uintptr_t>(p) % 16 == 0);
    CHECK(a.allocate(1024) == nullptr);
    CHECK(a.allocate(std::numeric_limits<std::size_t>::max()) == nullptr);
    CHECK(a.allocate(8, 3) == nullptr);

    a.reset();
    CHECK(a.used() == 0);
    CHECK(a.allocate(256, 1) != nullptr);
    CHECK(a.allocate(1, 1) == nullptr);

    return failures == 0 ? 0 : 1;
}
