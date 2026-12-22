#include "../src/moho/UISceneScripts.h"
#include "../src/moho/ScriptState.h"
#include "scenescripts_fixture.h"
extern "C" {
#include <lua.h>
}

namespace scenescripts {
using namespace Moho;
struct Native {
    ScriptState vm;
    ui::SceneScripts tables;
    ui::SceneScriptHost host;
    Native() {
        Eval(setup);
        host.state=vm.Get();
        host.exists=Exists;
        host.loadFonts=Fonts;
        host.installActions=Actions;
        host.script=[](lua_State* L,const char* path,const LuaReference* env) {
            int file=File(path);
            if (!Loaded(file)) return false;
            lua_getglobal(L,"fill");
            Check(env->Push());
            lua_pushnumber(L,file);
            Check(!lua_pcall(L,2,0,0));
            return true;
        };
    }
    void Initialize() { tables.Initialize(host);Check(!lua_gettop(vm.Get())); }
    void Eval(const std::string& code) { Check(!vm.Run(code,"@fixture") && !lua_gettop(vm.Get())); }
    std::string Text(const char* key,const char* group) {
        auto value=tables.Text(key,group);
        Check(!lua_gettop(vm.Get()));
        return value;
    }
    U Color(const char* key) {
        auto value=tables.Color(key);
        Check(!lua_gettop(vm.Get()));
        return value;
    }
    std::string Result() {
        auto* L=vm.Get();
        lua_getglobal(L,"result");
        std::string value=lua_tostring(L,-1);
        lua_pop(L,1);
        return value;
    }
};
} // namespace scenescripts
int main(int argc,char** argv) { return scenescripts::Run<scenescripts::Native>(argc,argv); }