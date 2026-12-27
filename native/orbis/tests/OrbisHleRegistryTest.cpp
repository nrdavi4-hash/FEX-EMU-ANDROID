#include "OrbisHle.h"

#include <cassert>
#include <cstdint>
#include <iostream>

int main() {
    OrbisHle::Registry registry;

    // These tuples collided with the old overlapping XOR key layout.
    const bool first = registry.registerFunction(
        1, 0, 0x00010002U,
        [](const std::uint64_t*, std::size_t) -> std::int64_t { return 11; });
    const bool second = registry.registerFunction(
        1, 1, 0x00000002U,
        [](const std::uint64_t*, std::size_t) -> std::int64_t { return 22; });

    assert(first);
    assert(second);
    assert(registry.size() == 2);

    assert(registry.dispatch(1, 0, 0x00010002U, nullptr, 0) == 11);
    assert(registry.dispatch(1, 1, 0x00000002U, nullptr, 0) == 22);

    const std::uint64_t args[] = {7, 9};
    const bool third = registry.registerFunction(
        2, 3, 4,
        [](const std::uint64_t* values, std::size_t count) -> std::int64_t {
            if (!values || count != 2) return -1;
            return static_cast<std::int64_t>(values[0] + values[1]);
        });

    assert(third);
    assert(registry.dispatch(2, 3, 4, args, 2) == 16);
    assert(registry.dispatch(9, 9, 9, nullptr, 0) ==
           OrbisHle::Registry::NotImplemented);
    assert(registry.dispatch(2, 3, 4, nullptr, 2) ==
           OrbisHle::Registry::NotImplemented);
    assert(!registry.registerFunction(
        1, 0, 1, OrbisHle::Handler{}));

    std::cout << "OrbisHleRegistryTest: PASS\n";
    return 0;
}
