#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Watch just the allocations of a temporary RType. Record the order that
// its fields (1), bases (2) and object storage (3) reach the allocator.
namespace {
std::uintptr_t watched[3];
unsigned frees;

void Watch(void* fields, void* bases, void* object) {
    watched[0] = reinterpret_cast<std::uintptr_t>(fields);
    watched[1] = reinterpret_cast<std::uintptr_t>(bases);
    watched[2] = reinterpret_cast<std::uintptr_t>(object);
    frees = 0;
}
void ObserveFree(void* p) {
    if (p) {
        for (unsigned i = 0; i < 3; ++i)
            if (reinterpret_cast<std::uintptr_t>(p) == watched[i]) frees = frees * 10 + i + 1;
        std::free(p);
    }
}
void FinishWatch() {
    const unsigned result = frees;
    Watch(nullptr, nullptr, nullptr);
    std::printf("%u ", result);
}
} // namespace
