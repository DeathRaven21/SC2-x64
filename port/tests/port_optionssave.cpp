#include "optionssave_fixture.h"
#include "../src/moho/OptionsMenu.h"
#include "../src/moho/UserPrefs.h"
#include "../src/moho/LuaTransfer.h"
extern "C" {
#include <lua.h>
}

namespace optionssave {
using namespace Moho;
struct Native {
    ScriptState vm;
    CUserPrefs prefs;
    OptionsMenuHost host;
    OptionsMenu menu{host};
    ui::Element widgets[count];
    Native() {
        Check(!vm.Run(script,"@setup"));
        host.lua=vm.Get();
        host.preferences=&prefs;
        host.localize=Lookup;
        host.restartPrompt=Prompt;
        prefs.save=[](const CUserPrefs&) { Save(); };
        for (int j=0;j<count;++j) {
            auto& v=menu.values.emplace_back();
            v.key=keys[j];
            v.type=OptionsMenu::Type(types[j]);
            if (j==2) v.bar=widgets+j;
            else {
                if (j!=6) v.label=widgets+j;
                for (int k=0;k<3;++k) v.choices.push_back({"",strings[k],numbers[k],k!=1});
            }
        }
    }
    LuaObject Get(const char* name) {
        lua_getglobal(vm.Get(),name);
        LuaObject value(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        return value;
    }
    void Start(const std::string& input) {
        Check(!vm.Run(input,"@case"));
        prefs.SetLocation("",trial.HasFile()?"fixture":"");
        prefs.WriteObject("profile",Get("profile"));
        host.blockPreferenceSave=trial.Block();
        host.adapterRestricted=trial.Restricted();
        host.viewCount=trial.Views();
        for (int j=0;j<count;++j) {
            auto& v=menu.values[j];
            v.changed=trial.Changed(j);
            v.restart=trial.Restart(j);
            v.index=trial.Index(j);
            v.number=trial.Number();
            v.set=Get(trial.HasSet(j)?"set":"absent");
            v.ignore=Get(trial.Filter(j)?"ignore":"absent");
        }
    }
    void Apply() { menu.SaveValues(trial.Force(),trial.ApplyFlag()); }
    void SaveNow() { menu.SavePreferences(); }
    void Dump() {
        Check(!lua_gettop(vm.Get()) && !lua_gettop(prefs.State()));
        auto profile=LuaCopyObject(prefs.Read("profile"),vm.Get());
        Check(profile.Push());
        lua_setglobal(vm.Get(),"profile");
        Check(!vm.Run("readback()","@result"));
        lua_getglobal(vm.Get(),"result");
        std::printf(" %s",lua_tostring(vm.Get(),-1));
        lua_pop(vm.Get(),1);
        for (auto& v:menu.values) std::printf(" %d%d",int(v.changed),int(v.restart));
    }
};
} // namespace optionssave
int main(int argc,char** argv) { return optionssave::Run<optionssave::Native>(argc,argv); }
