#include "../src/moho/UISceneScripts.h"
#include "../src/moho/LanguageSettings.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UIMap.h"
#include "scenefonts_fixture.h"
extern "C" {
#include <lua.h>
}

namespace scenefonts {
using namespace Moho;
struct Native {
    ScriptState vm;
    ui::SceneFonts fonts;
    ui::SceneScriptHost host;
    Native() {
        host.state=vm.Get();
        host.script=[](lua_State* L,const char* path,const LuaReference* env) {
            if (!scenefonts::Load(path)) return false;
            lua_getglobal(L,"fill");
            Check(env->Push());
            Check(!lua_pcall(L,1,0,0));
            return true;
        };
    }
    void Eval(const std::string& code) { Check(!vm.Run(code,"@fixture") && !lua_gettop(vm.Get())); }
    U Size() { return U(fonts.Size()); }
    void Begin() { Check(!Size()); }
    void End() { fonts.Clear();Check(!Size()); }
    void Load(const char* code) {
        LanguageSettings::Get().SetLanguageId(code);
        Check(fonts.Load(host)==script);
        Check(!lua_gettop(vm.Get()));
    }
    void Show(const char* key) {
        if (auto* f=fonts.Find(key)) Font(f->family.c_str(),f->size);
        else std::printf(" -");
    }
};
} // namespace scenefonts
int main(int argc,char** argv) {
    int result=scenefonts::Run<scenefonts::Native>(argc,argv);
    try {
        Moho::ui::CheckMapSize<60>(0x4444443);
        scenefonts::Check(false);
    } catch (const std::length_error& e) { std::puts(e.what()); }
    return result;
}