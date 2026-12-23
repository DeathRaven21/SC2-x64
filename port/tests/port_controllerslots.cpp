#include "../src/moho/HudControllerSlots.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/ArmyVariableData.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/ScriptState.h"
#include "controllerslots_fixture.h"
extern "C" {
#include <lua.h>
}

namespace controllerslots {
using namespace Moho;
struct Native {
    struct Rules : RRuleGameRules {
        RAbilityBlueprint* ability=nullptr;
        RAbilityBlueprint* FindAbility(const RResId&) override { return ability; }
        int ordinal=0;
        int NextBlueprintOrdinal() override { return ordinal++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
        bool ResolveName(std::string&) override { std::abort(); }
    } rules;
    ScriptState vm;
    RAbilityBlueprint bp{"unit_ability",&rules};
    RUnitBlueprint unitBp{"test",&rules};
    RAbilityBlueprint extra{"other_ability",&rules};
    UserUnit units[3];
    SSTIArmyVariableData army;
    ui::HudCommandHost host;
    ui::HudCommandScene layout{host};
    ui::Element buttons[8],flashes[8],clocks[8],labels[16];
    ui::Element counts[6];
    Native() {
        for (int j=0;j<2;++j) {
            auto* p=counts+j*3;
            layout.counts[j]={p,p+1,p+2};
        }
        Check(!vm.Run(script,"@controllerslots"));
        lua_getglobal(vm.Get(),"orders");
        layout.orders=LuaObject(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        rules.ability=&bp;
        unitBp.mGeneral.mMoveEnergyCost=256;
        for (int k=0;k<4;++k) {
            auto* row=labels+k*4;
            layout.costs[k]={row,row+1,row+2,row+3};
        }
    }
    void Apply(Trial t,Result& out) {
        ui::HudControllerSlots panel{layout,t.CostIndex(),{}, {}, {}};
        panel.refresh=[&](ui::Element& item) { ++out.slots[&item-buttons].refresh; };
        panel.texture=[&](ui::Element&,const char* image) { out.image=image; };
        ui::HudControllerSlots::Frame frame;
        frame.tick=t.Tick();
        frame.fraction=t.Fraction();
        frame.category=[&](const UserUnit& u,const char* name) { return t.Category(U(&u-units),name); };
        frame.army=t.Focus()?&army:nullptr;
        frame.rules=&rules;
        army.mUnknown10E=t.Escaped();
        army.mUnknown16C=t.NoRush();
        for (unsigned j=0;j<8;++j) {
            frame.held[j]=t.Held(j);
            layout.directions[j]={buttons+j,flashes+j,clocks+j,t.Initial(j),"",j%4};
            auto& icon=buttons[j];
            if (t.Prior()) layout.directions[j].ability="retained";
            icon.visible=t.Prior();
            icon.enabled=j%2;
            icon.buttonState=t.i%3;
            icon.style.textures.fill("old");
            flashes[j].visible=true;
            clocks[j].visible=true;
            clocks[j].style.fill=.25f;
            clocks[j].style.color=1234;
        }
        for (U j=0;j<16;++j) {
            labels[j].visible=t.Prior() && j%4==0;
            labels[j].style.text.clear();
        }
        for (U j=0;j<6;++j) {
            counts[j].visible=(t.i+j)%2;
            counts[j].style.text.clear();
        }
        layout.controllerAbilities.clear();
        if (t.Prior()) layout.controllerAbilities.emplace_back(t.Name());
        for (U j=0;j<2;++j) {
            auto& group=layout.controllerGroups[j];
            group.clear();
            if (t.Has(j)) group[t.Name()]=t.Value(j);
        }
        bp.mBlueprintId=t.Name();
        bp.mResourceId.mName=t.Name();
        bp.mCommandType=EAbilityCommandType(t.Type());
        bp.mActivateOnBuildProgress=.75f;
        bp.mActivationRetriggerDelay=.5f;
        bp.mCooldown=t.group?t.Duration(0):.6f;
        unitBp.mGeneral.mJumpCooldown=t.Duration(0);
        unitBp.mGeneral.mTeleportCooldown=t.Duration(1);
        extra.mBlueprintId=extra.mResourceId.mName="other_ability";
        extra.mCooldown=4;
        bp.mCanUseDuringNoRush=t.Allow();
        bp.mActivationConditions.clear();
        if (t.Condition()) {
            bp.mActivationConditions.resize(1);
            bp.mActivationConditions[0].mConditionType=EAACT_BuildProgress;
        }
        bp.mResource.mOnActivate.mSourceType="energy";
        bp.mResource.mOnActivate.mSourceAmount=63;
        ui::HudControllerSlots::Units selected;
        for (U j=0;j<t.Units();++j) {
            auto& unit=units[j];
            unit.mBlueprint=&unitBp;
            auto& data=unit.mUnitVariable;
            data.mUnknown04[2]=t.Block();
            data.mUnknown20=t.Building()?0x20:0;
            data.mUnknown2C[3]=t.Built();
            data.mUnknown04[3]=t.Stamp(0);
            data.mUnknown04[4]=t.Stamp(1);
            data.mAttributes.mCommandCaps=ERuleBPUnitCommandCaps(t.Mask(j));
            for (U row=0;row<3;++row) for (U k=0;k<3;++k) data.mUnknown3C[row][k]=t.Ammo(row,k);
            data.mAbilities.resize(int(t.HasAbility(j))+int(t.Extra(j)));
            U next=0;
            for (U k=0;k<2;++k) if (k?t.Extra(j):t.HasAbility(j)) {
                auto& a=data.mAbilities[next++];
                a.mBlueprint=k?&extra:&bp;
                a.mActivationTick=-1;
                a.mCooldownTick=int(t.Start());
                a.mName="entry";
                a.mState=EAbilityStateType(t.StateFor(j+k));
                a.mEnabled=t.EnabledFor(j+k);
            }
            selected.push_back(&unit);
        }
        if (t.group) {
            panel.Update(selected,frame,t.Keep());
            for (U j=0;j<6;++j) {
                out.show[j]=counts[j].visible;
                out.captions[j]=counts[j].style.text;
            }
            for (U j=0;j<2;++j)
                for (auto& entry:layout.controllerGroups[j])
                    out.maps[j][entry.first]=Bits(entry.second);
            for (auto& id:layout.controllerAbilities) out.ids.push_back(id.mName);
        } else panel.Assign(selected,frame,t.Name(),t.Ability(),t.Fixed());
        out.count=panel.costCount;
        for (unsigned j=0;j<4;++j) {
            auto& row=layout.costs[j];
            out.groups[j]=row.group->visible;
            if (out.groups[j]) {
                out.mass=row.mass->style.text;
                out.energy=row.energy->style.text;
            }
        }
        for (int j=0;j<8;++j) {
            auto& s=out.slots[j];
            auto& d=layout.directions[j];
            s.cap=d.command;
            s.id=d.ability;
            s.state=d.icon->buttonState;
            s.enabled=d.icon->enabled;
            s.visible=d.icon->visible;
            s.flash=d.flash->visible;
            s.clock=d.status->visible;
            s.fill=Bits(d.status->style.fill);
            s.color=d.status->style.color;
            for (int k=0;k<4;++k) s.paths[k]=d.icon->style.textures[k];
        }
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace controllerslots
int main(int argc,char** argv) {
    Moho::UNIT_RegisterEnums();
    return controllerslots::Run<controllerslots::Native>(argc,argv);
}
