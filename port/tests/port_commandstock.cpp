#include "../src/moho/HudCommandSlots.h"
#include "../src/moho/STIUnitVariable.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/UIScene.h"
#include "commandstock_fixture.h"

namespace commandstock {
using namespace Moho;
using Slots=ui::HudCommandSlots;
struct Spec:ISpec {
    int next=0;
    int NextBlueprintOrdinal() override { return next++; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Player {
    Spec spec;
    std::array<RUnitBlueprint,4> bp{{{"a",&spec},{"b",&spec},{"c",&spec},{"d",&spec}}};
    RWeaponBlueprint nuke{"nuke",&spec},defense{"defense",&spec};
    SSTIUnitVariableData frames[4];
    ui::Element buttons[8],counts[8],clocks[8];
    ui::Scene panel;
    Player() {
        nuke.mNukeWeapon=true;
        defense.mAntiNukeWeapon=true;
        bp[0].mResolvedWeapons={&nuke,&defense};
        for (int j=0;j<8;++j) {
            buttons[j].name=Key(j);
            counts[j].name=Key(j)+"_num";
            clocks[j].name="sb_"+Key(j);
            for (auto* c:{buttons+j,counts+j,clocks+j}) panel.AddLayer(*c);
        }
    }
    void Apply(Trial t,Result& result) {
        Slots::Names commands;
        std::vector<Slots::Member> selected;
        SEconValue money{t.Funds(1),t.Funds(0)};
        for (int j=0;j<t.Count();++j) {
            auto& frame=frames[j];
            frame.mAttributes.mCommandCaps=ERuleBPUnitCommandCaps(t.Mask(j));
            auto& general=bp[j].mGeneral;
            general.mMoveEnergyCost=t.Price(0);
            general.mJumpCooldown=t.Duration(j,0);
            general.mTeleportCooldown=t.Duration(j,1);
            frame.mUnknown04[3]=t.Stamp(j,0);
            frame.mUnknown04[4]=t.Stamp(j,1);
            frame.mUnknown2C[3]=t.Progress(j);
            for (int row=0;row<3;++row) for (int k=0;k<3;++k)
                frame.mUnknown3C[row][k]=t.Silo(j,row,k);
            selected.push_back({frame,&bp[j],t.Tele(j)});
        }
        nuke.mAmmo.mMassCost=t.Price(1);
        nuke.mAmmo.mEnergyCost=t.Price(2);
        defense.mAmmo.mMassCost=t.Price(3);
        defense.mAmmo.mEnergyCost=t.Price(4);
        for (int j=0;j<8;++j) {
            commands[j]=t.Command(j);
            buttons[j].enabled=(j+t.i)%2;
            buttons[j].userData=j+10;
            for (int k=0;k<4;++k) buttons[j].style.textures[k]="old"+std::to_string(k);
            counts[j].visible=clocks[j].visible=true;
            counts[j].style.text="prior";
            counts[j].style.color=1111;
            clocks[j].style.color=2222;
            clocks[j].style.fill=.25f;
        }
        ui::HudCommandCost stock;
        stock.offensive={-11,22};
        stock.defensive={-33,44};
        Slots::Update(panel,commands,selected,t.Tick(),t.Fraction(),t.Focus()?&money:nullptr,
                      stock,t.Preserve(),[&](ui::Element& button) { ++result.slots[&button-buttons].pushes; });
        result.stock[0]=stock.offensive.current;
        result.stock[1]=stock.offensive.capacity;
        result.stock[2]=stock.defensive.current;
        result.stock[3]=stock.defensive.capacity;
        for (int j=0;j<8;++j) {
            auto& r=result.slots[j];
            r.command=commands[j];
            r.tag=buttons[j].userData;
            r.enabled=buttons[j].enabled;
            r.count=counts[j].visible;
            r.number=counts[j].style.text;
            r.tint=counts[j].style.color;
            r.clock=clocks[j].visible;
            r.bar=clocks[j].style.color;
            r.fill=Bits(clocks[j].style.fill);
            for (int k=0;k<4;++k) r.textures[k]=buttons[j].style.textures[k];
        }
    }
};
} // namespace commandstock

int main(int argc,char** argv) {
    return commandstock::Run<commandstock::Player>(argc>1?std::atoi(argv[1]):2048);
}
