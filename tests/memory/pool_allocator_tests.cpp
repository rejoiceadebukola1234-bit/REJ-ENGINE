#include "check.hpp"
#include "rej/memory/pool_allocator.hpp"

#include <cstring>

int main() {
    rej::PoolAllocator pool(24, 3, 64);

    void* a = pool.allocate();
    void* b = pool.allocate();
    void* c = pool.allocate();
    CHECK(a && b && c && a != b && b != c && a != c);
    CHECK(pool.allocate() == nullptr);
    for (void* p : {a, b, c}) {
        CHECK(reinterpret_cast<std::uintptr_t>(p) % 64 == 0);
        std::memset(p, 0xAB, 24);
    }

    CHECK(pool.deallocate(b));
    CHECK(!pool.deallocate(b));
    CHECK(!pool.deallocate(nullptr));
    CHECK(!pool.deallocate(static_cast<std::byte*>(a) + 1));
    int outside = 0;
    CHECK(!pool.deallocate(&outside));
    CHECK(pool.available() == 1);
    CHECK(pool.allocate() == b);

    bool threw = false;
    try { rej::PoolAllocator bad(8, 4, 3); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);

    return failures == 0 ? 0 : 1;
}
