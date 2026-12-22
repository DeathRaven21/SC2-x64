#include "MauiGroup.h"
#include "MauiChildLua.h"

namespace Moho {
void CMauiGroup::RegisterReflection() {
    maui_lua::RegisterChildType<CMauiGroup>("CMauiGroup",".?AVCMauiGroup@Moho@@");
}
gpg::RType* CMauiGroup::GetClass() const { return gpg::RTYPE_Of<CMauiGroup>(); }
gpg::RRef CMauiGroup::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiGroup::CMauiGroup(const LuaObject& table,CMauiControl* parent)
    : CMauiControl(table,parent,"group") {
    RegisterReflection();
}

void MAUI_RegisterGroupMethods(lua_State* L) {
    maui_lua::RegisterChildMethods<CMauiGroup>(L,"CMauiGroup","moho.group_methods",
        "InternalCreateGroup","InternalCreateGroup(luaobj,parent) -- For internal use by CreateGroup()");
}
} // namespace Moho
