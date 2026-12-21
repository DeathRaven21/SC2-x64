#pragma once
#include "worldidle_native.h"
#include "worldclick_fixture.h"
#include "../src/moho/SpatialTree.h"
#include "../src/moho/ThreadDispatch.h"

namespace worldselect {
struct Click : Input {
    using Input::Input;
    SpatialTree tree;
    SpatialTreeEntry entries[3],extra[104];
    SSTIArmyVariableData army2;
    std::vector<UserEntity*> visible;
    U calls=0;
    void DriverProbe(U trial) {
        CSimDriver d(send,[]{ return std::int64_t(0x123456789); });
        U signals=0;
        d.mSignal=[&]{ ++signals; };
        d.mEpoch=1990+trial;
        for (int index:{-1,0,0,1,-1}) {
            d.SetFocusArmy(index);
            Show(d.mFocusArmy);Show(signals);Show(U(d.mPendingSince));Show(U(d.mPendingSince>>32));
            if (index==0 || (trial&1)) d.mPendingSince=0;
        }
    }
    void Begin(const ClickPlan& p) {
        db.mSource=p.Client();
        orders.armies.push_back(&army2);
        view.army=p.Focus();
        driver.mFocusArmy=-1;
        auto& settings=input.selection;
        tree.Resize(256,256);
        settings.scene=&tree;
        settings.visibleEntities=[this]{ ++calls;return visible; };
        settings.allowFocusChange=p.AllowChange();
        settings.allowAfterDefeat=p.AllowDefeated();
        settings.debugAllowed=p.Debug();
        WorldSelection::DebugAltClick=p.Alt();
        WorldSelection::SelectAnything=p.Anything();
        for (U j=0;j<2;++j) {
            auto& a=j==0?army:army2;
            a.mUnknown160=p.Defeated(j);
            if (p.Controls(j)) a.mSetC0.Add(0);
        }
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.mId={p.Id(j)};
            u.mBeingBuilt=p.Built(j);
            u.mUnitVariable.mUnknown20=std::uint64_t(p.State(j))<<32;
            const unsigned layer=p.Indexed(j)?0x100:0x200;
            float x=48.f+20*j;
            if (p.n%5) entries[j].Attach(tree,static_cast<UserEntity*>(&u),layer,{{x,0,24},{x+3,3,28}});
            else entries[j].Attach(tree,static_cast<UserEntity*>(&u),layer);
            if (p.Visible(j)) visible.push_back(&u);
        }
        if (p.n%67==0) for (auto& e:extra) e.Attach(tree,static_cast<UserEntity*>(units),0x100);
        visible.push_back(nullptr);
        if (p.Visible(1)) visible.push_back(&units[1]);
    }
    void Target(U j) {
        auto* u=j<3?units+j:nullptr;
        orders.SetWorldCursor({},u);
        Show(input.CanSelect(u));
    }
    void Request(int index) {
        Show(input.CanFocusArmy(index));
        input.RequestFocusArmy(index);
        Show(driver.mFocusArmy);
    }
    void Act(bool twice,U keys) {
        if (twice) input.DoubleClick(keys);
        else input.Click(keys);
        Show(driver.mFocusArmy);
        Show(calls);
        Show(view.selected.size());
        const auto selected=orders.Selected();
        U mask=0;
        for (U j=0;j<3;++j) if (selected.count(units+j)) mask|=1u<<j;
        Show(mask);
    }
    void End() {}
};
} // namespace worldselect
