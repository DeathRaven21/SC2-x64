#pragma once
#include "platoon.h"
#include <utility>

namespace platoontask {
using namespace platoon32;
static U current;
template<U kind> static void __cdecl Plan(U task) {
    Check(task==current && Word(task+0x24)==0);
    std::printf("P%u ",kind);
}
template<std::size_t... k> void Install(std::index_sequence<k...>) {
    // Only the child task factories are replaced. Wait, FactoryBuild
    // and the unassigned case run entirely in the original code.
    constexpr U factories[]{
        0x8dbd40,0x8dc460,0x8df250,0x8e1710,0x8c4fc0,0x8e28c0,0x902910,0x8cd630,
        0x8cfe10,0x8d2ed0,0x8ceed0,0,0x8d3ff0,0x8ffb60,0x8d44d0,0x8feaa0,
        0x8d4bb0,0x8c93e0,0x8c9d70,0x8d53d0,0x8d5f60,0x8f2b40,0x8e9530,0,
        0x8fa6e0,0x8fd220,0x8e0270,0x8c60e0,0x8e37d0,0x8d66a0,0x8d6db0,0x8d0870,
        0x8cb470,0x8d7a40,0x8d7380,0x8dde50,0,0x905a40};
    static_assert(sizeof...(k)==sizeof(factories)/sizeof(*factories));
    ((factories[k] ? HookJump(factories[k],reinterpret_cast<void*>(Plan<k>)):void()),...);
}
} // namespace platoontask
