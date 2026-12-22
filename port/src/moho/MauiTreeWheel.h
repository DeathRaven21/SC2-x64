#pragma once
#include "MauiControl.h"
#include <array>
#include <map>

namespace Moho {

// This PC control only constructs and tears down the wheel. The code at
// 0x9af8a0 releases three trees per entry. Keep the unexamined words opaque.
struct MauiTreeWheelEntry {
    using Payload=std::array<std::uint32_t,3>;
    using Tree=std::multimap<std::string,Payload>;
    struct Group {
        std::uint32_t value=0;
        Tree items;
    };
    std::string name;
    std::array<Group,3> groups;
};

class CMauiTreeWheel : public CMauiControl {
public:
    CMauiTreeWheel(const LuaObject&,CMauiControl*);                             // 0x9af1f0
    ~CMauiTreeWheel() override=default;                                         // 0x9af2a0
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x9af070
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x9af090
    void Draw(PrimitiveBatch&,unsigned) override {}                            // 0x9af2f0
    void Dump() override {}                                                    // 0x9af300
    bool HandleEvent(const MauiEvent&) override { return false; }               // 0x9af310

    static constexpr std::size_t MaxEntries=0xffffffffu/0x4c;                 // 0x9af660
    void ReserveEntries(std::size_t);
    std::uint32_t mValue=0;
    std::vector<MauiTreeWheelEntry> mEntries;
};

void MAUI_RegisterTreeWheelMethods(lua_State*);
} // namespace Moho
