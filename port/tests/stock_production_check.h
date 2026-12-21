#pragma once
#include "stock_player_ui.h"

namespace stockplay {
// Drive the construction scene with window messages at the actual positions.
// The tests read published state to tell predictions from completed work.
template<class Player>
struct ProductionCheck {
    Player& p;

    void Select(const char* id,unsigned modifiers=0,bool right=false) {
        auto& bar=p.panels.hud.Production();
        for (auto& slot:bar.Slots()) {
            if (slot.blueprint && slot.control && slot.blueprint->mBlueprintId==id) {
                p.PanelClick(slot.control->name.c_str(),right,modifiers);
                return;
            }
        }
        for (auto& slot:bar.Slots()) if (slot.blueprint)
            std::printf("Production slot %u %s\n",slot.index,slot.blueprint->mBlueprintId.c_str());
        throw std::runtime_error(std::string("Missing production slot ")+id);
    }

    void Tabs() {
        auto& bar=p.panels.hud.Production();
        auto slots=[&] {
            unsigned count=0;
            for (auto& item:bar.Slots()) if (item.blueprint) ++count;
            return count;
        };
        auto initial=slots();
        Require(bar.SelectedTab()==1 && initial,"Initial construction tab");
        p.PanelClick("rb_tab_2");
        p.Render(true);
        auto advanced=slots();
        Require(bar.SelectedTab()==2 && advanced,"Advanced construction tab");
        p.PanelClick("rb_tab_3");
        p.Render(true);
        Require(bar.SelectedTab()==3 && !slots(),"Locked experimental units");
        p.PanelClick("rb_tab_1");
        p.Render(true);
        Require(bar.SelectedTab()==1 && slots()==initial,"Return to basic units");
        std::printf("PC construction tabs basic %u advanced %u experimental 0\n",initial,advanced);
    }

    void Queue(UserUnit& owner,bool useButtons) {
        p.Render(true);
        auto& bar=p.panels.hud.Production();
        Require(bar.BuilderId()==owner.mId.value && bar.SelectedTab()==1,"Production owner");
        p.PanelClick("rb_tab_2");
        p.CapturePanel(".modules.png");
        Require(bar.SelectedTab()==2 && bar.Slots().front().blueprint,"Factory add-ons");
        p.PanelClick("rb_tab_1");
        p.Render(true);
        auto beat=[&](int n) { for (int i=0;i<n;++i) p.Update(.1);p.Render(true); };
        auto first=[&]() { return owner.mQueue->First(); };
        auto count=[&] { return first()?first()->Count():0; };
        Require(!first(),"Production queue already in use");
        p.PanelClick("pause_queue");
        p.PanelClick("repeat_queue");
        beat(6);
        auto& flags=owner.mUnitVariable.mFlags68;
        std::printf("Queue paused %d repeat %d\n",bool(flags[3]),bool(flags[8]));
        Require(flags[3] && flags[8],"Pause and repeat command");
        p.PanelClick("repeat_queue");
        if (useButtons) Select("uul0002",MK_SHIFT); else p.Key('E');
        auto* job=first();
        Require(job && job->mPending && job->mConstant.mBlueprint &&
                job->mConstant.mBlueprint->mBlueprintId=="uul0002","Engineer prediction");
        auto id=job->mConstant.mId;
        int requested=useButtons?5:1;
        Require(count()==requested,"Factory batch quantity");
        beat(6);
        Require(flags[3] && !flags[8] && count()==requested &&
                first() && !first()->mPending,"Paused simulation queue");
        Require(bar.Queue().front().commandId==id,"Grouped order ID");
        p.CapturePanel(".queue.png");
        p.PanelClick("buildqueue_1");
        Require(count()==requested+1,"Add to queue");
        beat(3);
        Require(count()==requested+1,"Added count in simulation");
        p.PanelClick("buildqueue_1",true,useButtons?MK_SHIFT:0);
        beat(3);
        Require(count()==1,"Decrease grouped queue");
        p.PanelClick("pause_queue");
        auto engineers=[&] {
            unsigned n=0;
            for (auto& [uid,e]:p.s.sim.mEntities->Units()) {
                auto* u=e->AsUnit();
                if (!u || (uid>>20)!=0 || u->IsBeingBuilt()) continue;
                if (u->GetUnitBlueprint()->mBlueprintId=="uul0002") ++n;
            }
            return n;
        };
        auto before=engineers();
        for (int i=0;i<800 && engineers()==before;++i) {
            p.Update(.1);
            if (!(i%20)) p.Render();
        }
        beat(30);
        std::printf("Engineer queue requested %d increased %d reduced 1 engineers %u to %u tick %d\n",
                    requested,requested+1,before,engineers(),p.s.sim.mTick);
        Require(engineers()==before+1 && !flags[3] && !flags[8] && !first(),"Engineer delivery");
        p.PanelClick("rb_tab_2");
        p.Render(true);
        unsigned available=0;
        RUnitBlueprint* addon=nullptr;
        for (auto& slot:bar.Slots()) {
            if (!slot.control || !slot.blueprint || !slot.control->enabled) continue;
            if (!addon) addon=slot.blueprint;
            ++available;
        }
        std::printf("Factory add-ons available %u\n",available);
        if (addon) {
            auto& name=addon->mBlueprintId;
            Select(name.c_str(),MK_CONTROL);
            Require(first() && first()->mConstant.mBlueprint==addon && count()==1,"Single factory add-on");
            beat(5);
            Require(first() && first()->mConstant.mBlueprint==addon && !first()->mPending,
                    "Confirmed factory add-on");
            bool blocked=false;
            for (auto& slot:bar.Slots()) if (slot.blueprint==addon && slot.control && !slot.control->enabled)
                blocked=true;
            Require(blocked,"Pending add-on disabled");
            for (int i=0;i<600 && first();++i) {
                p.Update(.1);
                if (!(i%16)) p.Render();
            }
            beat(5);
            std::printf("Factory add-on %s queue %d available %d tick %d\n",name.c_str(),count(),
                        ui::construction::CanUpgrade(owner,name),p.s.sim.mTick);
            Require(!first() && !ui::construction::CanUpgrade(owner,name),"Applied factory add-on");
        }
    }
};
} // namespace stockplay
