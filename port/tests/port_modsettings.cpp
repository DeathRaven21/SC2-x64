#include "FrontendMods.h"
#include "UserPrefs.h"
#include "LuaTable.h"
#include "modsettings_fixture.h"
extern "C" {
#include <lua.h>
}

namespace modsettings {
using namespace Moho;
struct Native {
    CUserPrefs prefs;
    ScriptState user;
    bool enabled=false,dirty=false;
    SessionModSettings mods{enabled,dirty};
    Native() {
        prefs.save=[this](const CUserPrefs& p) {
            Check(&p==&prefs);
            Save(Enabled(),Dirty());
        };
    }
    void Setup(const std::string& data,bool active,bool changed) {
        prefs.SetLocation("",HasFile()?"fixture":"");
        enabled=active;
        dirty=changed;
        auto L=user.Get();
        Check(!user.Run("__active_mods={} input="+data,"@modsettings"));
        lua_getglobal(L,"input");
        prefs.WriteObject("profile",LuaObject(L,-1));
        lua_pop(L,1);
    }
    void MarkChanged() { mods.MarkChanged(); }
    void Set(bool flag) {
        mods.SetEnabled(prefs,user.Get(),flag);
        Check(!lua_gettop(user.Get()) && !lua_gettop(prefs.State()));
    }
    U Stored() const {
        auto value=prefs.Read(Field());
        if (LuaIsNil(value)) return 0;
        Check(value.Push() && lua_isboolean(prefs.State(),-1));
        U result=1+lua_toboolean(prefs.State(),-1);
        lua_pop(prefs.State(),1);
        return result;
    }
    bool Active() const {
        lua_getglobal(user.Get(),"__active_mods");
        bool result=lua_istable(user.Get(),-1);
        lua_pop(user.Get(),1);
        return result;
    }
    bool Enabled() const { return mods.enabled; }
    bool Dirty() const { return mods.skirmishChanged; }
};
} // namespace modsettings
int main(int argc,char** argv) { return modsettings::Run<modsettings::Native>(argc,argv); }
