#pragma once
#include "stock_player_ui.h"
#include "../src/moho/SimEconomy.h"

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
        for (const char* name:{"buildbar_leftarrow","buildbar_rightarrow"}) {
            auto* arrow=p.panels.hud.ProductionScene().Find(name);
            Require(arrow && !arrow->visible,"Desktop construction arrows stay hidden");
            int x=int((arrow->rect.x0+arrow->rect.x1)*.5f),y=int(arrow->rect.y0)+2;
            Require(bar.Hover(x,y).control!=arrow && p.panels.hud.At(x,y)!=arrow,
                    "No invisible navigation above the build tabs");
        }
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

    void Gantry() {
        auto& sim=p.s.sim;
        auto* L=p.s.L;
        Require(!IsWindowVisible(p.host.window),"Private gantry test");
        // The start provides only a commander and two engineers. Place and
        // fund the gantry here, then let the player buy research and build.
        auto& cash=*sim.mArmies[0]->GetEconomy();
        cash.Give({2800,850,20},true);
        char create[128];
        std::snprintf(create,sizeof create,"gantry=assert(CreateUnit('uub0011',1,780,%.9g,331))",
                      sim.mMap->TerrainSample(780,331));
        stockskirmish::Script(sim.mLua,create);
        auto advance=[&](int n) { for (int k=0;k<n;++k) p.Update(.1); };
        advance(30);
        auto find=[&](const char* name) -> UserUnit* {
            for (auto& [id,e]:sim.mEntities->Units()) {
                auto* u=e->AsUnit();
                if (u && (id>>20)==0 && !u->IsBeingBuilt() && u->GetUnitBlueprint()->mBlueprintId==name)
                    return p.s.receiver.FindUnit({id});
            }
            return nullptr;
        };
        auto* owner=find("uub0011");
        Require(owner && owner->mQueue,"Published gantry");
        auto origin=owner->mPosition;
        p.v.Focus(origin.x,origin.z,64);
        p.Render(true);
        p.Click(origin);
        p.CapturePanel(".locked.png");
        auto& bar=p.panels.hud.Production();
        auto offered=[&] {
            for (auto& item:bar.Slots())
                if (item.blueprint && item.blueprint->mBlueprintId=="uux0101" &&
                    item.control && item.control->visible && item.control->enabled) return true;
            return false;
        };
        Require(p.s.driver.mSelection.Contains(owner->mId.value) &&
                bar.BuilderId()==owner->mId.value && !offered(),"Locked Fatboy II button");
        stockskirmish::Script(L,R"lua(
            local keys=import('/lua/ui/game/buildmodedata.lua').buildModeKeys.uub0011
            for k,v in pairs(keys[1] or keys) do
                if v=='uux0101' then gantryKey=k end
            end
            assert(gantryKey)
        )lua");
        lua_getglobal(L,"gantryKey");
        auto* binding=lua_tostring(L,-1);
        Require(binding && binding[0] && !binding[1],"Fatboy II keyboard mapping");
        int key=binding[0];
        lua_pop(L,1);
        lua_pushnil(L);
        lua_setglobal(L,"gantryKey");
        auto before=cash.mTotals.mValues[0];
        p.Key('B');
        Require(p.panels.production.Focused(),"Gantry keyboard focus");
        p.Key(key);
        Require(!p.panels.production.Focused() && !owner->mQueue->First(),"Locked build shortcut");
        stockskirmish::Script(L,"UIBuildUnit('uux0101',1)");
        Require(!owner->mQueue->First(),"Locked production prediction");
        advance(10);
        auto balance=cash.mTotals.mValues[0];
        std::printf("Gantry locked key %c mass %.3f to %.3f energy %.3f to %.3f tick %d\n",
                    key,before.mMass,balance.mMass,before.mEnergy,balance.mEnergy,sim.mTick);
        Require(!owner->mQueue->First() && balance.mMass>=before.mMass &&
                balance.mEnergy>=before.mEnergy && !find("uux0101"),"Locked production charge");

        p.PanelClick("b_research");
        auto& tree=*p.panels.research;
        int points=tree.Available();
        Require(tree.Open() && tree.Group()=="LAND" && points>=13,"Gantry research point supply");
        p.PanelClick("ULU_FATBOY");
        Require(!tree.LastPurchase() && tree.Available()==points,"Missing Fatboy II prerequisites");
        for (auto* id:{"ULB_RANGE","ULU_ARTILLERY","ULU_FATBOY"}) {
            p.PanelClick(id);
            Require(tree.LastPurchase(),"Gantry research purchase");
        }
        Require(tree.Available()==points-13,"Experimental predicted research cost");
        p.PanelClick("button_close");
        advance(25);
        p.CapturePanel(".unlocked.png");
        Require(offered() && bar.BuilderId()==owner->mId.value && !owner->mQueue->First(),
                "Unlock visible without reselecting gantry");
        stockskirmish::Script(L,"assert(IsCompletedResearch(GetResearchId('ULU_FATBOY')) and GetResearchCosts()==0)");
        std::printf("Gantry unlocked at tick %d after 13 research\n",sim.mTick);
        Select("uux0101");
        auto* order=owner->mQueue->First();
        Require(order && order->mPending && order->Type()==UNITCOMMAND_BuildFactory &&
                order->mConstant.mBlueprint && order->mConstant.mBlueprint->mBlueprintId=="uux0101",
                "Fatboy II mouse prediction");
        auto paid=cash.mTotals.mValues[0],income=cash.mTotals.mValues[1];
        advance(10);
        auto* confirmed=owner->mQueue->First();
        auto& stored=cash.mTotals.mValues[0];
        float mass=paid.mMass+10*income.mMass-stored.mMass;
        float energy=paid.mEnergy+10*income.mEnergy-stored.mEnergy;
        std::printf("Gantry accepted tick %d mass %.3f energy %.3f\n",sim.mTick,mass,energy);
        Require(confirmed && !confirmed->mPending && confirmed->Count()==1 &&
                std::fabs(mass-600)<.01f && std::fabs(energy-2350)<.01f,"Fatboy II payment");
        for (int i=0;i<1500 && (!find("uux0101") || owner->mQueue->First());++i) {
            advance(1);
            if (i%50==0) p.Render();
        }
        auto* unit=find("uux0101");
        Require(unit && !owner->mQueue->First(),"Fatboy II player deployment");
        advance(20);
        p.v.Focus(unit->mPosition.x,unit->mPosition.z,78);
        p.host.Post(WM_MOUSEMOVE,0,MAKELPARAM(15,210));
        p.controls.Poll();
        p.CapturePanel(".deployed.png");
        Require(p.v.scene.Find(unit->mId.value) && !lua_gettop(L),"Deployed Fatboy II model");
        std::printf("Gantry deployed %u at tick %d\n",unit->mId.value,sim.mTick);

        // Repeat the original shortcut on the same selection. Cancel using
        // the visible queue after the simulation has accepted payment.
        auto firstId=unit->mId.value;
        auto initial=stored;
        income=cash.mTotals.mValues[1];
        p.Key('B');
        p.Key(key);
        auto* second=owner->mQueue->First();
        Require(second && second->mPending && second->mConstant.mBlueprint &&
                second->mConstant.mBlueprint->mBlueprintId=="uux0101","Unlocked build shortcut");
        if (p.panels.production.Focused()) p.Key('B');
        advance(10);
        p.CapturePanel(".queue.png");
        auto* next=owner->mQueue->First();
        Require(next && !next->mPending && next->Count()==1,"Unlocked shortcut simulation");
        auto charged=stored;
        p.PanelClick("buildqueue_1",true);
        advance(10);
        p.Render(true);
        std::printf("Gantry cancel tick %d mass %.3f %.3f %.3f energy %.3f %.3f %.3f\n",sim.mTick,
                    initial.mMass,charged.mMass,stored.mMass,initial.mEnergy,charged.mEnergy,stored.mEnergy);
        Require(!owner->mQueue->First() && p.s.receiver.FindUnit({firstId}) &&
                std::fabs(initial.mMass+10*income.mMass-charged.mMass-600)<.01f &&
                std::fabs(initial.mEnergy+10*income.mEnergy-charged.mEnergy-2350)<.01f &&
                std::fabs(initial.mMass+20*income.mMass-stored.mMass)<.01f &&
                std::fabs(initial.mEnergy+20*income.mEnergy-stored.mEnergy)<.01f,
                "Second Fatboy II charge and full cancellation refund");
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
        auto queueHit=[&](const char* name,bool occupied) {
            auto* slot=p.panels.Find(name);
            Require(slot && slot->visible==occupied,"Production queue slot visibility");
            const int x=(slot->rect.x0+slot->rect.x1)/2,y=(slot->rect.y0+slot->rect.y1)/2;
            Require(p.panels.hud.OnProduction(x,y)==occupied &&
                    p.panels.At(x,y)==(occupied?slot:nullptr),"Only occupied slots intercept the map");
        };
        queueHit("buildqueue_1",false);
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
        queueHit("buildqueue_1",true);
        queueHit("buildqueue_2",false);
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
            auto key="addon_checkbox_"+std::to_string(slot.index);
            auto* box=p.panels.Find(key.c_str());
            Require(box && !box->visible && slot.control->style.textures[3]==
                    "/textures/ui/common/pc/10_7/ingame/slot_bgs/empty.dds","Available add-on background");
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
            for (auto& slot:bar.Slots()) if (slot.blueprint==addon && slot.control && !slot.control->enabled) {
                auto key="addon_checkbox_"+std::to_string(slot.index);
                auto* box=p.panels.Find(key.c_str());
                Require(box && box->visible,"Queued add-on checkbox");
                auto& r=slot.control->rect;
                const int x=(r.x0+r.x1)/2,y=(r.y0+r.y1)/2;
                Require(bar.Hover(x,y).blueprint==addon && p.panels.At(x,y)==slot.control &&
                        !bar.Hit(x,y).control,"Queued add-on accepts hover only");
                Require(!p.panels.info.TipVisible(),"Queued add-on dismissed its cost");
                auto move=[&](int mx,int my) {
                    p.host.Post(WM_MOUSEMOVE,0,MAKELPARAM(mx,my));
                    p.controls.Poll();
                    p.Render(true);
                };
                move(x+2,y);
                Require(!p.panels.info.TipVisible(),"Same slot kept add-on cost dismissed");
                move(15,210);
                move(x,y);
                Require(p.panels.info.TipVisible(),"Queued add-on cost returns on re-entry");
                std::puts("Factory add-on cost hidden until pointer re-entry");
                blocked=true;
            }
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
