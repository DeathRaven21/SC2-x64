#include "CommandList.h"
#include "gpg/RVectorType.h"

// 0x7f73d0. Capacity growth determines when all weak references relink.
// The original appends through the same insert helper as ordinary orders.
namespace gpg {
template<> void RVectorType<Moho::ScopedWeakPtr<Moho::CUnitCommand>>::SetCount(
        void* p,unsigned count) const {
    auto& commands=*static_cast<Vector*>(p);
    if (count>commands.size())
        Moho::InsertWeak(commands,commands.size(),count-commands.size(),{});
    else if (count<commands.size()) commands.erase(commands.begin()+count,commands.end());
}
} // namespace gpg

namespace Moho {
void ReserveCommands(CUnitCommandList& v,unsigned capacity) {
    if (capacity>0x1fffffffu) throw std::length_error("vector<T> too long");
    if (capacity>v.capacity()) {
        CUnitCommandList fresh;
        fresh.reserve(capacity);
        for (const auto& link:v) fresh.push_back(link);                        // 0x7f9630, forward order
        v.swap(fresh);
    }
}

void COMMAND_RegisterList() {
    using Link=ScopedWeakPtr<CUnitCommand>;
    using WireLink=WeakPtr<CUnitCommand>;
    static_assert(sizeof(Link)==sizeof(WireLink) && std::is_standard_layout_v<Link>);
    CUnitCommand::RegisterReflection();
    gpg::RTYPE_Register(&typeid(Link),gpg::RTYPE_Of<WireLink>(),
                        ".?AV?$WeakPtr@VCUnitCommand@Moho@@@Moho@@");
    // 0x7f7ea0. Each archive item is a weak reference to a tracked command.
    gpg::RTYPE_RegisterVector<Link>(
        ".?AV?$vector@V?$WeakPtr@VCUnitCommand@Moho@@@Moho@@"
        "V?$allocator@V?$WeakPtr@VCUnitCommand@Moho@@@Moho@@@std@@@std@@");
}
} // namespace Moho
