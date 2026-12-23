#include "../src/moho/HudCommandSetup.h"
#include "../src/moho/HudCommandScene.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/UserUnit.h"
#include "../src/moho/ScriptState.h"
#include "abilityslots_fixture.h"
extern "C" {
#include <lua.h>
}

namespace abilityslots {
using namespace Moho;
struct Spec:ISpec {
    int next=0;
    int NextBlueprintOrdinal() override { return next++; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Player {
    ScriptState vm;
    Spec spec;
    ui::HudCommandHost host;
    ui::HudCommandScene layout{host};
    ui::HudCommandSetup setup;
    ui::HudAbilitySlots& slots=setup.abilities;
    ui::Element buttons[8],clocks[8],counts[8],basic[6];
    ui::Scene panel;
    std::array<RAbilityBlueprint,count> bp{{{"a",&spec},{"b",&spec},{"c",&spec},{"d",&spec},{"e",&spec}}};
    UserUnit units[4];
    Player() {
        Check(!vm.Run(script,"@abilityslots"));
        lua_getglobal(vm.Get(),"orders");
        layout.orders=LuaObject(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        layout.panel.scene=&panel;
        for (int k=0;k<6;++k) { basic[k].name=fixed[k];panel.AddLayer(basic[k]); }
        for (int i=0;i<8;++i) {
            buttons[i].name=Key(i);
            clocks[i].name="sb_"+Key(i);
            panel.AddLayer(buttons[i]);
            counts[i].name=Key(i)+"_num";
            panel.AddLayer(clocks[i]);
            panel.AddLayer(counts[i]);
        }
    }
    void Apply(Trial t,Result& result) {
        layout.available.clear();
        for (int j=0;j<count;++j) {
            auto& b=bp[j];
            b.mBlueprintId=b.mResourceId.mName=ids[j];
            b.mOrderBitmapId=t.Bitmap(j);
            b.mShowCmdButtonWhenDisabled=t.Show(j);
            b.mCanUseDuringNoRush=t.Allow(j);
            b.mCommandType=EAbilityCommandType(t.Type(j));
            b.mActivationRetriggerDelay=t.Delay(j);
            b.mCooldown=t.Duration(j);
            b.mActivateOnBuildProgress=.75f;
            b.mActivationConditions.clear();
            if (t.Build()) {
                b.mActivationConditions.resize(1);
                b.mActivationConditions[0].mConditionType=EAACT_BuildProgress;
            }
            b.mResource.mOnActivate.mSourceType=t.Source(j);
            b.mResource.mOnActivate.mSourceAmount=t.Price(j);
            if (t.Available(j)) layout.available.emplace_back(ids[j]);
        }
        ui::HudAbilitySlots::Units selected;
        for (int u=0;u<t.Units();++u) {
            units[u].mBeingBuilt=t.Unfinished(u);
            auto& frame=units[u].mUnitVariable;
            frame.mAttributes.mCommandCaps=ERuleBPUnitCommandCaps(t.Caps(u));
            frame.mUnknown04[2]=t.Block();
            frame.mUnknown20=t.Building()?0x20:0;
            frame.mUnknown2C[3]=t.Progress();
            auto& entries=frame.mAbilities;
            entries.clear();
            for (int j=0;j<count;++j) if (t.Present(u,j)) {
                auto k=entries.size();
                entries.resize(k+1);
                auto& a=entries[k];
                a.mBlueprint=&bp[j];
                a.mName=t.Tag(j);
                a.mState=EAbilityStateType(t.State(u,j));
                a.mActivationTick=t.Stamp(u,j);
                a.mCooldownTick=t.Start(u,j);
                a.mEnabled=t.Enabled(u,j);
            }
            selected.push_back(units+u);
        }
        for (int i=0;i<8;++i) {
            layout.buttons[i]=t.Reserved(i)?"command":"";
            buttons[i].enabled=i%2;
            buttons[i].userData=t.Reserved(i)?1:0;
            slots.owners[i]=t.Prior(i)<0?nullptr:&bp[t.Prior(i)];
            for (int k=0;k<4;++k) buttons[i].style.textures[k]="old"+std::to_string(k);
            clocks[i].style.color=2222;
            clocks[i].style.fill=.25f;
            clocks[i].visible=true;
        }
        SEconValue money{t.Funds(1),t.Funds(0)};
        ui::HudAbilitySlots::Frame frame{t.Tick(),t.Fraction(),t.Focus()?&money:nullptr,
                                         t.Focus() && t.NoRush(),t.Focus() && t.Escape()};
        auto refresh=[&](ui::Element& e) {
            for (int i=0;i<8;++i) if (&e==buttons+i) ++result.slots[i].refresh;
        };
        if (t.setup) {
            for (auto& button:basic) button.enabled=false;
            setup.Select(layout,selected,frame,nullptr,"",refresh);
            result.Selection(layout.common);
            for (auto& button:basic) result.Fixed(button.enabled);
            for (auto& id:layout.available) result.Tag(id.mName.c_str());
            for (auto& id:layout.buttons) result.Tag(id.c_str());
        } else slots.Update(layout,selected,frame,t.Keep(),refresh);
        for (auto& a:layout.abilities)
            result.Record(int(a.mBlueprint-bp.data()),a.mState,a.mEnabled,a.mCooldownTick,a.mName.c_str());
        for (auto& name:layout.names) result.Name(name.c_str());
        for (int i=0;i<8;++i) {
            auto& s=result.slots[i];
            s.owner=slots.owners[i]?int(slots.owners[i]-bp.data()):buttons[i].userData==1?-2:-1;
            s.enabled=buttons[i].enabled;
            s.visible=clocks[i].visible;
            s.color=clocks[i].style.color;
            s.fill=Bits(clocks[i].style.fill);
            for (int k=0;k<4;++k) s.path[k]=buttons[i].style.textures[k];
        }
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace abilityslots
int main(int argc,char** argv) {
    return abilityslots::Run<abilityslots::Player>(argc>1?std::atoi(argv[1]):512);
}
