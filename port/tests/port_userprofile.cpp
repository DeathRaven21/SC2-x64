#include "../src/moho/UserPrefsLua.h"
#include "userprofile_fixture.h"
extern "C" {
#include <lua.h>
}
namespace profiletest {
using namespace Moho;
struct Native {
    CUserPrefs data;
    UserPrefsLua host{data};
    ScriptState state;
    lua_State* L=state.Get();
    Native() {
        host.Register(L);
        data.RefreshProfileName("none");
        Check(data.Read("profile").Type()==LUA_TNIL);
    }
    void Script(const std::string& script) {
        Check(!state.Run(script,"@profiles") && !lua_gettop(L));
    }
    void Select(const std::string& name,U id,bool supplied) {
        data.SelectProfile(L,name,supplied?id:0);
        Check(!lua_gettop(L) && !lua_gettop(data.State()));
    }
    std::string Result() {
        lua_getglobal(L,"result");
        std::string s=lua_tostring(L,-1);
        lua_pop(L,1);
        return s;
    }
};
} // namespace profiletest
int main(int argc,char** argv) { return profiletest::Run<profiletest::Native>(argc,argv); }
