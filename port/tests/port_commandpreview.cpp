#include "../src/moho/HudCommandAction.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/ArmyVariableData.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UIScene.h"
#include "../src/moho/ClientManager.h"
#include "commandpreview_fixture.h"
extern "C" {
#include <lua.h>
}

namespace commandpreview {
using namespace Moho;
struct Native {
    struct Rules : RRuleGameRules {
        RAbilityBlueprint* ability=nullptr;
        int next=1;
        RAbilityBlueprint* FindAbility(const RResId& id) override {
            Lookup(id.mName.c_str());
            return ability;
        }
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
        bool ResolveName(std::string&) override { std::abort(); }
    } rules;
    ScriptState vm;
    RAbilityBlueprint ability{"controller_base_id",&rules};
    RUnitBlueprint unitBp{"silo",&rules};
    RWeaponBlueprint weapons[2]{{"nuke",&rules},{"anti",&rules}};
    CClientManagerImpl manager{0,0,false};
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{1};
    UserUnit units[2];
    SSTIArmyVariableData army;
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    ui::HudCommandHost host;
    ui::HudCommandScene layout{host};
    ui::HudCommandAction action{layout,orders};
    ui::HudCommandInput pad=action.Inputs();
    ui::Scene panel;
    ui::Element label;
    Native() {
        action.sound=Sound;
        view.lua=vm.Get();
        view.army=0;
        orders.rules=&rules;
        orders.armies.resize(1);
        Check(!vm.Run(script,"@commandpreview"));
        lua_getglobal(view.lua,"orders");
        layout.orders=LuaObject(view.lua,-1);
        lua_pop(view.lua,1);
        layout.panel.scene=&panel;
        label.name="label_abil_name";
        panel.AddLayer(label);
        for (int i=0;i<2;++i) {
            units[i].mId={100u+U(i)};
            units[i].mBlueprint=&unitBp;
            auto& w=weapons[i];
            w.mNukeWeapon=i==0;
            w.mAntiNukeWeapon=i==1;
            w.mAmmo.mEnergyCost=Trial::Cost(i,0);
            w.mAmmo.mMassCost=Trial::Cost(i,1);
        }
    }
    void Test(Trial t) {
        rules.ability=t.Ability()?&ability:nullptr;
        orders.armies[0]=t.Owner()?&army:nullptr;
        view.selected.clear();
        for (U i=0;i<t.Units();++i) view.selected.try_emplace(100+i,&units[i]);
        unitBp.mResolvedWeapons.clear();
        for (U i=0;i<t.Weapons();++i) unitBp.mResolvedWeapons.push_back(weapons+i);
        for (int g=0;g<3;++g)
            for (int p=0;p<3;++p) units[0].mUnitVariable.mUnknown3C[g][p]=t.Stock(g,p);
        army.mEconomy.mValues[0]={t.Funds(0),t.Funds(1),0};
        label.visible=t.Visible();
        label.style.text="previous";
        layout.directions[0].command=t.Cap();
        layout.directions[0].ability=t.Id();
        MauiEvent e{};
        e.type=MET_JoystickButtonPress;
        e.button=EMJB_DPadUp;
        Check(pad.Button(e) && !lua_gettop(view.lua));
        Report(label.visible,label.style.text);
    }
};
} // namespace commandpreview
int main(int argc,char** argv) {
    Moho::UNIT_RegisterEnums();
    return commandpreview::Run<commandpreview::Native>(argc,argv);
}
