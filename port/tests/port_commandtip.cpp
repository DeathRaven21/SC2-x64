#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/HudCommandTooltip.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UIScene.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitEnums.h"
#include "../src/moho/WeaponBlueprint.h"
#include "commandtip_fixture.h"
extern "C" {
#include <lua.h>
}

namespace commandtip {
using namespace Moho;
struct Spec:ISpec {
    int next=0;
    int NextBlueprintOrdinal() override { return next++; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};

struct Player {
    ScriptState vm;
    ui::HudCommandTooltip tips;
    ui::Scene panel;
    ui::Element items[Count],sender;
    Spec spec;
    RUnitBlueprint first{"sample",&spec};
    RAbilityBlueprint ability{"test_ability",&spec},other{"alternate",&spec};
    RWeaponBlueprint nuke{"nuke",&spec},defense{"defense",&spec};
    Player() {
        if (vm.Run(script,"@commandtip")) std::abort();
        auto* L=vm.Get();
        lua_getglobal(L,"orders");
        tips.orders=LuaObject(L,-1);
        lua_getglobal(L,"keys");
        tips.keys=LuaObject(L,-1);
        lua_pop(L,2);
        tips.color=Shortage;
        first.mResolvedWeapons={&nuke,&defense};
        nuke.mNukeWeapon=true;
        defense.mAntiNukeWeapon=true;
        for (int i=0;i<Count;++i) {
            items[i].name=names[i];
            panel.AddLayer(items[i]);
        }
    }
    void Apply(Trial t) {
        for (int i=0;i<Count;++i) {
            items[i].visible=(t.i+i)%2;
            items[i].order=100+i*3;
            items[i].style.color=0xabcd0000u+i;
            items[i].style.text="prior";
        }
        auto& bp=(t.i&4)?ability:other;
        bp.mCommandType=t.Toggle()?EACT_Toggle:EACT_Immediate;
        bp.mDisplayName=t.Title();
        bp.mActivatedDisplayName=t.ActiveTitle();
        bp.mResource.mOnActivate.mSourceType=t.Source();
        bp.mResource.mOnActivate.mSourceAmount=t.Cost(2);
        first.mGeneral.mMoveEnergyCost=t.Cost(1);
        nuke.mAmmo.mMassCost=t.Cost(0);
        nuke.mAmmo.mEnergyCost=t.Cost(1);
        defense.mAmmo.mMassCost=t.Cost(1);
        defense.mAmmo.mEnergyCost=t.Cost(2);
        auto& stock=tips.stock;
        stock.nuke=true;
        stock.antiNuke=stock.emp=stock.redirect=false;
        stock.offensive={t.Stock(0),t.Stock(1)};
        stock.defensive={t.Stock(2),t.Stock(3)};
        bool launcher=false,escort=false;
        for (int j=0;j<t.Units();++j) {
            if (t.Launcher(j)) launcher=true;
            else if (t.Other(j)) escort=true;
        }
        SEconValue balance{t.Stored(1),t.Stored(0),0};
        if (!tips.CommandEnter(t.Gate()==1?nullptr:&panel,t.Gate()!=2,t.Gate()==0?nullptr:&sender,t.Action(),
                               {t.Command(),t.Ability()?&bp:nullptr,t.Active(),launcher && !escort,
                                &first,unsigned(t.Units()),t.Gate()==3?nullptr:&balance})) std::abort();
        if (lua_gettop(vm.Get())) std::abort();
    }
    int Flags() const {
        auto& c=tips.stock;
        return c.nuke | (c.antiNuke<<1) | (c.emp<<2) | (c.redirect<<3);
    }
    bool Visible(int i) { return items[i].visible; }
    int Order(int i) { return items[i].order; }
    U Color(int i) { return items[i].style.color; }
    const char* Text(int i) { return items[i].style.text.c_str(); }
};
} // namespace commandtip
int main(int argc,char** argv) {
    Moho::UNIT_RegisterEnums();
    return commandtip::Run<commandtip::Player>(argc>1?std::atoi(argv[1]):4096);
}
