#pragma once
#include "stock_play_setup.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/GameColors.h"
#include "../src/moho/SimulationTime.h"

namespace stockplay {
// A quick independent exercise for each entry in the shipped map list.
// Drive the same HWND, including the selected faction's construction and
// research scenes. Keep the longer 001 build sequence as a separate test.
template<class Player>
void CheckMap(Player& p,const Launch& launch,const char* output,bool localSession=false) {
    using stockskirmish::Require;
    const auto& map=launch.map;
    auto& s=p.s;
    Require(!IsWindowVisible(p.host.window),"Visible map inspection");
    Require(s.sim.mMap->Width()==map.width && s.sim.mMap->Height()==map.height,"Map dimensions");
    Require(p.v.world.map->Width()==map.width && p.v.world.map->Height()==map.height,"View dimensions");
    auto area=s.sim.mMap->PlayableArea();
    auto camera=p.v.controller.playable;
    Require(camera.x0==area.x0 && camera.x1==area.x1 && camera.y0==area.y0 &&
            camera.y1==area.y1,"Camera and playable bounds");
    std::printf("Playable %d %d %d %d\n",area.x0,area.y0,area.x1,area.y1);
    auto& start=map.starts[launch.start-1];
    auto& commander=*s.receiver.FindUnit({0});
    auto position=commander.mPosition;
    Require(std::hypot(position.x-start.x,position.z-start.z)<2,"Player start position");
    auto& match=launch.match;
    for (unsigned index=0;index<match.sides.size();++index) {
        auto& seat=match.sides[index];
        auto marker=std::find_if(map.starts.begin(),map.starts.end(),
            [&](const auto& slot) {return slot.army==seat.army;});
        Require(marker!=map.starts.end(),"Missing launch marker");
        auto army=stockskirmish::Actor(s.sim,index<<20).GetPosition();
        // The launch summary rounds coordinates to tenths. Some starts are
        // fractional, so retain enough digits for a PC spawn comparison.
        std::printf("Map spawn %u %.9g %.9g\n",index+1,army.x,army.z);
        Require(std::hypot(army.x-marker->x,army.z-marker->z)<2,"Army start position");
        auto& state=s.sim.mArmies.at(index)->mVariable;
        Require(state.mFaction==seat.faction-1,"Army faction");
        auto& colors=GetGameColors();
        Require(state.mPlayerColor==colors.Primary(seat.color,state.mFaction) &&
                state.mArmyColor==colors.Icon(seat.color,state.mFaction),"Army palette");
        if (!match.settings.empty()) {
            auto rush=match.Option("NoRushOption");
            int delay=rush.empty() || rush=="Off"?0:std::stoi(rush)*600;
            Require(state.mUnknown16C==std::max(0,delay-s.sim.mTick),"Army rush timer");
            Require(state.mPersonality==(seat.personality.empty()?"Human":seat.personality),"Army AI level");
            for (unsigned j=0;j<match.sides.size();++j)
                Require(state.mSets[ALLIANCE_Ally].Contains(j)==
                        (index==j || (seat.team>0 && seat.team==match.sides[j].team)),"Army alliances");
            std::printf("Seat %u %s team %d color %u %s\n",index+1,seat.army.c_str(),seat.team,
                        seat.color+1,state.mPersonality.c_str());
        }
    }
    auto& clients=s.client.clients;
    int speed=match.Option("GameSpeed")=="fast"?4:(launch.menuSpeed?1:0);
    std::printf("Opening speed %d expected %d\n",clients.GameSpeed(),speed);
    Require(clients.GameSpeed()==speed,"Lobby speed");
    p.Key(VK_ADD);
    // SetupLocal (0xa80f70) requests (1,0,true) even for a scenario
    // whose Lua options say normal. Lobby connections use their own flags.
    const bool adjustable=localSession || match.Option("GameSpeed")=="adjustable";
    Require(clients.GameSpeed()==(adjustable?speed+1:speed),"Adjustable speed");
    if (localSession) std::printf("PC speed %d to %d\n",speed,clients.GameSpeed());
    p.Key(VK_SUBTRACT);
    Require(clients.GameSpeed()==speed,"Restore lobby speed");
    p.Render(true);
    Require(!p.panels.hud.MapVisible() && !p.panels.map.IconCount(),"Fresh profile hides the minimap");
    p.PanelClick("b_minimap");
    p.Render(true);
    Require(p.panels.hud.MapVisible() && p.panels.map.IconCount(),"Minimap reveals starting units");
    p.Click(position);
    Require(s.driver.mSelection.Contains(0),"Opening selection");
    p.Render(true,output);
    auto& ui=p.panels.hud;
    auto& bar=ui.Production();
    Require(ui.ProductionVisible() && bar.BuilderId()==0,"Opening construction panel");
    const char* generators[]={"uub0702","ucb0702","uib0702"};
    auto generator=std::string(generators[launch.match.sides[0].faction-1]);
    unsigned count=0;
    const ui::Element* available=nullptr;
    for (auto& slot:bar.Slots()) if (slot.blueprint) {
        ++count;
        if (slot.blueprint->mBlueprintId==generator) available=slot.control;
    }
    Require(available,"Faction power generator");
    Require(p.panels.info.VisibleGroup()>0,"Commander hover");
    auto bounds=available->rect;
    p.host.Post(WM_MOUSEMOVE,0,MAKELPARAM((bounds.x0+bounds.x1)/2,(bounds.y0+bounds.y1)/2));
    p.controls.Poll();
    p.CapturePanel(".cost.png");
    Require(!p.panels.info.VisibleGroup() && p.panels.info.TipVisible(),"Construction tooltip");
    auto origin=s.camera.Project(position);
    p.host.Post(WM_MOUSEMOVE,0,MAKELPARAM(std::lround(origin.x),std::lround(origin.y)));
    p.controls.Poll();
    p.Render(true);
    Require(p.panels.info.VisibleGroup()>0 && !p.panels.info.TipVisible(),"Restore world hover");
    p.construction.Select(generator.c_str());
    Require(GetUserCommandMode(s.L).name=="build","Faction generator placement");
    p.Key(VK_ESCAPE);
    p.Key(VK_TAB);
    auto& tree=*p.panels.research;
    Require(tree.Open() && tree.Group()=="LAND" && tree.Nodes()>0,"Faction research");
    p.CapturePanel(".research.png");
    auto land=tree.Nodes();
    auto* naval=tree.Find("rb_naval");
    Require(naval && naval->enabled,"PC naval tab");
    unsigned tabs=1;
    for (auto* name:{"rb_air","rb_naval","rb_structures","rb_commander"}) {
        auto before=tree.Group();
        Require(tree.Find(name)->enabled,"Research category enabled");
        p.PanelClick(name);
        const bool empty=launch.match.sides[0].faction==3 && std::string(name)=="rb_naval";
        Require(tree.Group()!=before && (!tree.Nodes())==empty && (!tree.Links())==empty &&
                (!empty || tree.Group()=="NAVAL"),"Switch research tab");
        auto suffix=std::string(".research-")+(name+3)+".png";
        p.CapturePanel(suffix.c_str());
        std::printf("Research %s nodes %u links %u\n",tree.Group().c_str(),tree.Nodes(),tree.Links());
        ++tabs;
    }
    p.Key(VK_TAB);
    Require(!tree.Open(),"Close faction research");
    for (int i=0;i<20;++i) p.Update(.1/GameSpeedMultiplier(speed));
    p.Render(true);
    Require(s.sim.mTick==30 && !s.sim.mStopped && !p.host.quit,"Live simulation");
    Require(!lua_gettop(s.L) && !lua_gettop(s.sim.mLua),"Map exercise Lua stacks");
    std::printf("Map player %s %s builds %u land %u tabs %u icons %u tick %d\n",
                map.id.c_str(),generator.c_str(),count,land,tabs,p.panels.map.IconCount(),s.sim.mTick);
    if (auto* ai=s.sim.mSkirmish)
        std::printf("AI active %d land %d amphibious %d research %d\n",
                    ai->mActive,ai->mLandMap,ai->mAmphibiousMap,ai->mResearchRequired);
    if (match.sides.size()>2) {
        std::vector<bool> ordered(match.sides.size(),false);
        for (int tick=31;tick<=600;++tick) {
            p.Update(.1/GameSpeedMultiplier(speed));
            Require(s.sim.mTick==tick && !s.sim.mStopped,"Team simulation");
            if (tick%10) continue;
            for (unsigned i=1;i<match.sides.size();++i) {
                for (auto& [id,e]:s.sim.mEntities->ArmyRange(i)) {
                    auto* unit=e->AsUnit();
                    if (unit && unit->mCommandQueue && unit->mCommandQueue->Front()) {
                        ordered[i]=true;
                        break;
                    }
                }
            }
            if (tick%100==0) p.Render();
        }
        for (unsigned i=1;i<match.sides.size();++i) {
            if (match.sides[i].personality.empty()) continue;
            unsigned built=0;
            for (auto& [id,e]:s.sim.mEntities->ArmyRange(i)) {
                auto* u=e->AsUnit();
                if (u && (id&0xfffffu)>2 && !u->IsBeingBuilt()) ++built;
            }
            std::printf("Computer %u orders %d completed %u tick %d\n",i+1,int(ordered[i]),built,s.sim.mTick);
            Require(ordered[i] && built,"AI army did not start production");
        }
        p.CapturePanel(".team.png");
        Require(!lua_gettop(s.L) && !lua_gettop(s.sim.mLua),"Lobby player Lua stacks");
    }
    p.v.library.Verify();
}
} // namespace stockplay
