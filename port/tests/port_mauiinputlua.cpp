#include "mauitext_native.h"
#include "mauiinputlua_fixture.h"
#include "../src/moho/MauiInputLua.h"
#include "../src/moho/MauiInputSettings.h"

namespace mauitest {
struct Native : TextRoot {
    Native() {
        MAUI_RegisterInputCoreMethods(vm.Get());
        Run("assert(GetBuildVersion and HashString and not AnyInputCapture)");
        MAUI_RegisterInputMethods(vm.Get());
        Run("assert(not pcall(AddInputCapture,{})) assert(not pcall(RemoveInputCapture,false))");
    }
    void Append(bool value) { MauiInputSettings::autoAppendMode=value; }
    bool Disabled() { return MauiInputSettings::disableMouseEvents; }
    U Tag() {
        auto* L=vm.Get();
        lua_getglobal(L,"hash");
        Check(lua_islightuserdata(L,-1));
        auto token=reinterpret_cast<std::uintptr_t>(lua_touserdata(L,-1));
        lua_pop(L,1);
        Check(token==U(token));
        return U(token);
    }
    void CloseControls() {
        End();
        Run("assert(not pcall(AddInputCapture,item))");
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::InputLuaCases<mauitest::Native>(argc,argv); }
