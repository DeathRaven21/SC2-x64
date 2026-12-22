#include "../src/moho/UserPrefsLua.h"
#include "userprefslua_fixture.h"
extern "C" {
#include <lua.h>
}

namespace prefslua {
using namespace Moho;
struct Native {
    CUserPrefs prefs;
    UserPrefsLua host{prefs};
    LuaInitGroups groups;
    UserPreferenceBindings bindings{groups,host};
    ScriptState vm;
    int saves=0;
    Native() {
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
        prefs.SetLocation("memory","profile");
        prefs.save=[this](const CUserPrefs& data){ Check(&data==&prefs);++saves; };
    }
    std::string Eval(Trial t) {
        if (t.index==1) host.Register(vm.Get());
        host.modes.clear();
        for (U i=0;i<t.Count();++i) host.modes.push_back({t.Type(i),t.Quality(i)});
        auto* L=vm.Get();
        if (vm.Run(t.Source(),"@fixture")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));std::abort();
        }
        Check(!saves && !lua_gettop(L) && !lua_gettop(prefs.State()));
        lua_getglobal(L,"result");
        std::string text=lua_tostring(L,-1);
        lua_pop(L,1);
        return text;
    }
    bool Pending() const { return prefs.SavePending(); }
    void Clear() {
        int expected=Pending()?1:0;
        prefs.Flush();
        prefs.Flush();
        Check(saves==expected);
        saves=0;
    }
};
} // namespace prefslua
int main(int argc,char** argv) { return prefslua::Run<prefslua::Native>(argc,argv); }
