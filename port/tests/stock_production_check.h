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
        auto& panel=p.panels;
        auto labels=[&] {
            const auto* e=panel.hud.ProductionScene().Find("buildmode_tab1");
            return e && e->visible && e->style.text=="1";
        };
        p.Key('B');
        p.Render(true);
        Require(panel.production.Focused() && labels(),"Build mode focus and labels");
        p.Key('2');
        p.Render(true);
        Require(bar.SelectedTab()==2 && slots()==advanced,"Build mode advanced tab");
        p.Key('1');
        p.Key('E');
        auto mode=GetUserCommandMode(p.s.L);
        Require(bar.SelectedTab()==1 && mode.name=="build" && mode.data.Push(),"Keyboard placement");
        lua_getfield(p.s.L,-1,"name");
        const char* id=lua_tostring(p.s.L,-1);
        Require(id && std::string(id)=="uub0702","Keyboard power generator");
        lua_pop(p.s.L,2);
        p.Key(VK_ESCAPE);
        p.Render(true);
        Require(!panel.production.Focused() && !labels() && !panel.Modal(),"Build mode escape");
        if (!GetUserCommandMode(p.s.L).name.empty()) p.Key(VK_ESCAPE);
        p.ModifiedKey(VK_SHIFT,'B');
        Require(panel.production.Focused(),"Shift-B keyboard focus");
        p.Key('B');
        p.Render(true);
        Require(!panel.production.Focused() && !labels() && !panel.Modal() &&
                GetUserCommandMode(p.s.L).name.empty() && !lua_gettop(p.s.L),"Close build mode");
        std::printf("Build mode B, 2, 1, E power generator, Escape and Shift-B passed\n");
    }

    void Queue(UserUnit& owner,bool batch) {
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
        // Feed both events before any draw so the key sees the button's
        // immediate state, even if the simulation has not replied yet.
        auto checked=[&](const char* name) {
            auto* button=p.panels.Find(name);
            Require(button && button->visible && button->enabled,name);
            return button->checked;
        };
        p.PanelClick("pause_queue");
        Require(checked("pause_queue") && owner.mFlag221,"Immediate pause check");
        p.Key('L');
        Require(!checked("pause_queue") && !owner.mFlag221,"L resumes after click");
        if (batch) p.Key('L');
        else p.PanelClick("pause_queue");
        p.PanelClick("repeat_queue");
        Require(checked("pause_queue") && checked("repeat_queue"),"Immediate queue checks");
        p.PanelClick("pause_queue",true);
        p.PanelClick("repeat_queue",true);
        Require(checked("pause_queue") && checked("repeat_queue") && owner.mFlag221 && owner.mFlag220,
                "Right click leaves queue toggles alone");
        std::printf("PC queue click and L updated before redraw at tick %d\n",p.s.sim.mTick);
        beat(6);
        auto& flags=owner.mUnitVariable.mFlags68;
        std::printf("Queue paused %d repeat %d\n",bool(flags[3]),bool(flags[8]));
        Require(flags[3] && flags[8],"Pause and repeat command");
        p.PanelClick("repeat_queue");
        Require(!checked("repeat_queue") && checked("pause_queue"),"Clear only repeat");
        if (batch) {
            p.Key('B');
            p.ModifiedKey(VK_SHIFT,'E');
            p.Key('B');
            Require(!p.panels.production.Focused(),"Factory keyboard release");
        } else Select("uul0002");
        auto* job=first();
        Require(job && job->mPending && job->mConstant.mBlueprint &&
                job->mConstant.mBlueprint->mBlueprintId=="uul0002","Engineer prediction");
        auto id=job->mConstant.mId;
        int requested=batch?5:1;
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
        p.PanelClick("buildqueue_1",true,batch?MK_SHIFT:0);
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
