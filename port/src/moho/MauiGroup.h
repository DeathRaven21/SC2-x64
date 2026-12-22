#pragma once
#include "MauiControl.h"

namespace Moho {
class CMauiGroup final : public CMauiControl {
public:
    CMauiGroup(const LuaObject& table,CMauiControl* parent=nullptr);           // 0x99af60
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x99ade0
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x99ae00
    void Draw(PrimitiveBatch&,unsigned) override {}                            // 0x99afe0
};
void MAUI_RegisterGroupMethods(lua_State*);
} // namespace Moho
