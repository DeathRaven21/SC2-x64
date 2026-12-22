#include "userlist_native.h"
#include "hudfire_fixture.h"
#include "../src/moho/HudFire.h"

namespace userlist {
struct FireProbe : Native {
    Moho::ui::Scene scene;
    Moho::ui::Element group,button;
    FireProbe() {
        group.name="g_firemode";
        button.name="orders_firemode";
        scene.AddLayer(group);
        scene.AddLayer(button);
    }
    void Test(U i) {
        FireCase trial{i};
        Session(true);
        view.selected.clear();
        for (U j=0;j<trial.Count();++j) {
            auto& unit=units[j];
            unit.mDead=trial.Dead(j);
            auto& attrs=unit.mUnitVariable.mAttributes;
            attrs.mCommandCaps=ERuleBPUnitCommandCaps(trial.Caps(j));
            attrs.mFireState=EFireState(trial.State(j));
            view.selected.try_emplace(12+j,&unit);
        }
        group.visible=true;
        auto& paths=button.style.textures;
        paths={};
        Moho::ui::HudFire bar{scene};
        switch (trial.Action()) {
        case 0: bar.Refresh(orders.Selected());break;
        case 1: bar.Set(orders,EFireState(trial.Mode()));break;
        case 2: bar.Cycle(trial.NoView()?nullptr:&orders);break;
        }
        trial.Report(group.visible,paths[0],paths[2],paths[1],paths[3]);
    }
};
} // namespace userlist
int main(int argc,char** argv) { return userlist::Run<userlist::FireProbe>(argc,argv); }
