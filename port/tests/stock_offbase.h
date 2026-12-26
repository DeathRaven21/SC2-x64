#pragma once
#include "stock_tutorial_end.h"
#include <initializer_list>
#include <utility>
#include "../src/moho/ResearchView.h"

namespace stockoffbase {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

inline constexpr stockcampaign::Mission level{
    "SC2_CA_U02","UEF","uul0001","<LOC SCENARIO_0426>",3,13,463,1,0,0,0
};

inline std::string Read(lua_State* L,const std::string& expr) {
    Require(!gpg::LoadLuaChunk(L,expr.c_str(),"@offbase") &&
            !lua_pcall(L,0,1,0) && lua_isstring(L,-1),"offbase value");
    std::string result=lua_tostring(L,-1);
    lua_pop(L,1);
    return result;
}

struct Operation {
    stocktutorial::Orders& actions;
    stockworld::Session& view=actions.view;
    lua_State* S=view.sim.mLua;
    stocktutorial::Production production{actions};

    void Opening() {
        auto& goals=view.objectives.items;
        Require(goals.size()==2 && goals[0]->title.find("<LOC SCENARIO_0428>")==0 &&
                goals[0]->progress=="(0/9)" && goals[1]->title.find(level.objective)==0 &&
                goals[1]->progress=="(0/15)","Off Base primary objectives");
        Script(S,R"lua(
            assert(ScenarioInfo.PartNumber==1 and not ScenarioInfo.Options.NoNIS)
            assert(ScenarioInfo.M1_obj10.Active and ScenarioInfo.M1_obj20.Active)
            assert(table.getsize(ScenarioInfo.P2_ObjectiveAirUnits)==9)
            assert(table.getsize(ScenarioInfo.P1_EnemyObjStructures)==15)
        )lua");
        MauiEvent mouse;
        mouse.type=MET_MouseEnter;
        mouse.x=640;
        mouse.y=360;
        actions.viewport.HandleEvent(mouse);
        actions.Wait(12);
        auto& camera=actions.Camera();
        auto& unit=actions.commander;
        const auto area=camera.playable;
        // The PC restores the commander position and then intersects
        // the camera ray with the slope below the unit.
        auto f=camera.Focus();
        const float offset=(unit.mPosition.y-f.y)/std::tan(camera.Pitch());
        std::printf("off base focus %.9g %.9g %.9g zoom %.9g heading %.9g pitch %.9g\n",
                    f.x,f.y,f.z,camera.Distance(),camera.Yaw(),camera.Pitch());
        Require(!camera.IsNISMode() && std::abs(f.x-unit.mPosition.x)<.01f &&
                std::abs(camera.Pitch()-1.163547f)<.0001f && std::abs(camera.Yaw()-3.141593f)<.0001f &&
                std::abs(f.z+offset-unit.mPosition.z)<.01f && std::abs(camera.Distance()-140)<.1f &&
                area.x0==272 && area.y0==496 && area.x1==844 && area.y1==812,"Off Base handoff");
        // The transport must actually drop its commander on the
        // plateau. An unboarded commander remains on the original cliff.
        const auto marker=actions.Marker("INTRONIS_Transport_Group_Formup_01");
        Require(std::hypot(unit.mPosition.x-marker.x,unit.mPosition.z-marker.z)<1.f,
                "Off Base commander form-up");
        Script(S,"assert(not ScenarioInfo.PLAYER_CDR:IsUnitState('Attached'))");
        std::printf("off base commander landed %.3f %.3f tick %d\n",
                    unit.mPosition.x,unit.mPosition.z,view.sim.mTick);
        Script(view.L,"assert(not playerSync.inactive and not playerSync.locked and not playerSync.nis)");
        actions.Select(unit);
        production.Place(unit,"uub0002",{421,0,649});
        auto engineers=actions.Own("uul0002");
        Require(engineers.size()==1,"Off Base engineer");
        actions.Select(*engineers.front());
        auto deposit=actions.Position("Scenario.MasterChain._MASTERCHAIN_.Markers['Mass 01'].position");
        production.Place(*engineers.front(),"uub0701",deposit);
        actions.Wait(5);

        // The opening six Wasps start idle. A double-click selects the
        // flight, then a move through the marked patrol starts combat.
        auto fighters=actions.Own("uua0101");
        Require(fighters.size()==6,"Off Base Wasps");
        actions.Select(*fighters.front(),true);
        Require(view.orders.Selected().size()==6,"Off Base fighter group selection");
        actions.Wheel(-3);
        gpg::Vector3 patrol{690,0,579};
        patrol.y=view.sim.mMap->SurfaceHeight(patrol.x,patrol.z);
        actions.RightClick(patrol,RULEUCC_Move);
        for (int i=0;i<1200 && goals.size()<3;++i) actions.step();
        Require(goals.size()==3 && goals[2]->title.find("<LOC SCENARIO_0430>")==0 &&
                goals[2]->progress=="(0/1)","Off Base research assignment");
        Script(S,"assert(ScenarioInfo.S1_obj10.Active and ScenarioInfo.ResearchData.ObjectiveUnlock[1]=='UAU_GUNSHIP')");
        for (int t=0;t<1200;++t) {
            auto factories=actions.Own("uub0002");
            if (factories.size()==1 && !factories.front()->mBeingBuilt) break;
            actions.step();
        }
        auto factories=actions.Own("uub0002");
        Require(factories.size()==1 && !factories.front()->mBeingBuilt,"Off Base air factory");
        auto& factory=*factories.front();
        actions.Aim(factory.mPosition);
        actions.Wheel(3);
        actions.Select(factory);
        auto extractors=actions.Own("uub0701");
        bool active=false;
        for (auto* u:extractors)
            if (std::abs(u->mPosition.x-deposit.x)<.1f && std::abs(u->mPosition.z-deposit.z)<.1f &&
                !u->mBeingBuilt) active=true;
        Require(active && extractors.size()==3,"Off Base mass deposit");
        std::printf("off base air factory and Mass 01 complete by tick %d\n",view.sim.mTick);
        for (int i=0;i<2;++i) production.Queue(factory,"uua0102");
        // Give the bombers time to clear the pad. The patrol may take
        // another pass before the last gunship is destroyed.
        actions.Wait(600);
        for (int t=0;t<1100 && goals[0]->complete=="incomplete";++t) actions.step();
        Require(goals[0]->complete=="complete" && goals[0]->progress=="(9/9)","Look to the Skies");
        std::printf("off base intercepted %s by tick %d\n",goals[0]->progress.c_str(),view.sim.mTick);
        // The script pays the reward after the completion dialogue.
        // The campaign prerequisite and Broadsword cost two and three
        // research points respectively.
        const char* funded="return ArmyBrains[1]:GetEconomyStored('RESEARCH')>=5 and 'yes' or 'no'";
        for (int t=0;t<20 && Read(S,funded)!="yes";++t) actions.Wait(10);
        BuyAir({{"UAB_VETERANCYEXPERIENCERATE",2},{"UAU_GUNSHIP",3}},15);
        Require(goals[2]->complete=="complete" && goals[2]->progress=="(1/1)","Research Technology");
        for (int i=0;i<28;++i) production.Queue(factory,"uua0103");
        actions.Select(*engineers.front());
        production.Place(*engineers.front(),"uub0102",{390,0,610});
        actions.Select(unit);
        production.Place(unit,"uub0102",{434,0,628});
    }

    void BuyAir(std::initializer_list<std::pair<const char*,int>> techs,int wait) {
        auto& goal=*view.objectives.items.at(2);
        ui::ResearchView tech(view.L,view.orders,production.painter);
        if (!tech.Load(1280,720)) throw std::runtime_error(tech.Error());
        auto click=[&](const char* id) {
            auto* node=tech.Find(id);
            Require(node && node->enabled,"Off Base research button");
            auto rect=node->rect;
            auto* hit=tech.At((rect.x0+rect.x1)/2,(rect.y0+rect.y1)/2);
            Require(hit==node,"Off Base research hit");
            if (!tech.Click(*hit)) throw std::runtime_error(tech.Error());
        };
        for (const auto& [id,cost]:techs) {
            if (!tech.Toggle(true)) throw std::runtime_error(tech.Error());
            if (tech.Group()!="AIR") click("rb_air");
            Require(tech.Open() && tech.Group()=="AIR" && tech.Available()>=cost,"Off Base Air research");
            click(id);
            Require(tech.LastPurchase(),"Off Base research purchase");
            tech.Close();
            actions.Wait(wait);
            auto check=std::string("assert(ArmyBrains[1]:HasResearched('")+id+"'))";
            Script(S,check.c_str());
            std::printf("off base research %s %s tick %d\n",id,goal.progress.c_str(),view.sim.mTick);
        }
    }

    // Only attack units already marked by the active stock objective.
    // Prioritize the shield generator and choose the next surviving
    // target by script index after each change in objective progress.
    std::string LivingTarget(const char* field,const char* priority="") {
        std::string expr=std::string("local group=ScenarioInfo.")+field+" local preferred='"+priority+"' "+R"lua(
            local first=nil
            for k,u in group do
                if not u:IsDead() then
                    if u:GetUnitId()==preferred then return tostring(k) end
                    if not first or k<first then first=k end
                end
            end
            return first and tostring(first) or ""
        )lua";
        auto index=Read(S,expr);
        return index.empty()?index:std::string("ScenarioInfo.")+field+"["+index+"]";
    }
    void Strike(const char* field,const char* priority="") {
        auto item=LivingTarget(field,priority);
        if (item.empty()) return;
        auto target=actions.Position(item+":GetPosition()");
        actions.RightClick(target,RULEUCC_Attack);
        std::printf("off base attack %s at %.1f %.1f tick %d\n",field,target.x,target.z,view.sim.mTick);
    }

    // Several units can overlap on screen when they leave the factory.
    // Double-click a visible member of the group at its home base.
    std::size_t SelectGroup(const char* blueprint,bool land=false) {
        auto units=actions.Own(blueprint);
        Require(!units.empty(),"Off Base unit group unavailable");
        auto& viewport=actions.viewport;
        auto& camera=actions.Camera();
        std::vector<EntId> ids;
        for (auto* u:units)
            if (!u->mBeingBuilt && (land?u->mPosition.z>520:u->mPosition.x<510)) ids.push_back(u->mId);
        for (auto id:ids) {
            auto* u=view.receiver.FindUnit(id);
            if (!u || u->mDead) continue;
            actions.Aim(u->mPosition);
            // A moving target may have left the view during a drag.
            u=view.receiver.FindUnit(id);
            if (!u || u->mDead) continue;
            auto pixel=camera.Project(u->mPosition);
            if (pixel.x<=200 || pixel.x>=1080 || pixel.y<=145 || pixel.y>=575) continue;
            viewport.cursor.viewDistance=camera.Distance();
            MauiEvent mouse;
            mouse.type=MET_MouseMotion;
            mouse.x=std::lround(pixel.x);
            mouse.y=std::lround(pixel.y);
            viewport.HandleEvent(mouse);
            if (viewport.cursor.current.target.Get()!=u) continue;
            actions.Select(*u,true);
            auto selected=view.orders.Selected().size();
            Require(selected>0,"Off Base empty group");
            std::printf("off base group %s %zu selected tick %d\n",blueprint,selected,view.sim.mTick);
            return selected;
        }
        throw std::runtime_error(std::string("no visible unit in group ")+blueprint);
    }

    int Ready() {
        int count=0;
        for (auto* u:actions.Own("uua0103"))
            if (!u->mBeingBuilt && u->mPosition.x<510) ++count;
        return count;
    }
    void Charlie() {
        auto& goals=view.objectives.items;
        auto& towers=*goals.at(1);
        // The factory continues building while each sortie flies east.
        // Start the next sortie when six finished ships are at home.
        actions.Wait(1780);
        for (int sortie=1;sortie<=4 && towers.complete=="incomplete";++sortie) {
            if (sortie!=1) {
                auto factories=actions.Own("uub0002");
                Require(!factories.empty(),"air factory lost");
                actions.Aim(factories.front()->mPosition);
                actions.Wheel(3);
            }
            for (int i=0;i<180 && Ready()<6 && towers.complete=="incomplete";++i) actions.Wait(10);
            if (towers.complete=="complete") break;
            if (Ready()==0) break;
            SelectGroup("uua0103");
            actions.Wheel(-3);
            for (int pass=0;pass<20 && towers.complete=="incomplete" && !view.orders.Selected().empty();++pass) {
                auto before=towers.progress;
                Strike("P1_EnemyObjStructures","ucb0202");
                for (int i=0;i<850 && before==towers.progress && !view.orders.Selected().empty();++i)
                    actions.step();
                std::printf("off base defenses %s tick %d\n",towers.progress.c_str(),view.sim.mTick);
                if (before==towers.progress) break;
            }
        }
        Require(towers.complete=="complete" && towers.progress=="(15/15)","On the Defensive");
    }

    void SecondPhase() {
        auto& list=view.objectives.items;
        for (int i=0;i<1800 && list.size()<5;++i) actions.step();
        Require(list.size()==5,"Off Base second phase");
        for (unsigned i=0;i<3;++i) Require(list[i]->complete=="complete","Off Base first phase");
        Require(list[3]->title.find("<LOC SCENARIO_0432>")==0 && list[3]->progress=="(0/5)" &&
                list[4]->title.find("<LOC SCENARIO_0434>")==0 && list[4]->progress=="(0/4)",
                "Base of Operations and Economic Meltdown");
        Require(actions.Own("uub0001").size()==3,"Coleman's factories");
        auto& area=actions.Camera().playable;
        std::printf("off base second phase tick %d area %d %d %d %d land factories %zu\n",
                    view.sim.mTick,area.x0,area.y0,area.x1,area.y1,actions.Own("uub0001").size());
        Require(area.y0<300 && !actions.Camera().IsNISMode(),"Off Base map expansion");
        Script(S,R"lua(
            assert(ScenarioInfo.PartNumber==2 and ScenarioInfo.P1_EndPartCounter==2)
            assert(not ScenarioInfo.P1_AttacksAllowed)
            assert(not ScenarioInfo.M1_obj10.Active and not ScenarioInfo.M1_obj20.Active)
            assert(ScenarioInfo.M2_obj10.Active and ScenarioInfo.S2_obj10.Active)
            assert(table.getsize(ScenarioInfo.P2_PrimaryObjectiveFactories)==5)
            assert(table.getsize(ScenarioInfo.SecondaryEconUnits)==4)
        )lua");
    }
};

struct Finale {
    Operation& game;
    stocktutorial::Orders& actions=game.actions;
    stockworld::Session& view=game.view;
    stocktutorial::Production& production=game.production;

    void Focus(gpg::Vector3 p) {
        auto& camera=actions.Camera();
        // Move a camera-length at a time. A point far behind the camera
        // cannot directly supply a usable screen-space drag.
        for (int n=0;n<8 && camera.Distance()<285;++n) actions.Wheel(-1);
        for (int n=0;n<18;++n) {
            auto focus=camera.Focus();
            float dx=p.x-focus.x,dz=p.z-focus.z;
            float length=std::hypot(dx,dz);
            if (length<camera.Distance()*.24f) break;
            float scale=std::min(1.f,camera.Distance()*.28f/length);
            gpg::Vector3 next{focus.x+dx*scale,0,focus.z+dz*scale};
            next.y=view.sim.mMap->SurfaceHeight(next.x,next.z);
            auto pixel=camera.Project(next);
            actions.drag(std::clamp(int(640-pixel.x),-260,260),std::clamp(int(360-pixel.y),-260,260));
            actions.Wait(5);
        }
        actions.Aim(p);
        for (int n=0;n<10 && camera.Distance()>174;++n) actions.Wheel(1);
        actions.Aim(p);
    }
    UserUnit* Airfield() {
        auto factories=actions.Own("uub0002");
        Require(!factories.empty(),"Off Base lost the air factory");
        return factories.front();
    }
    int Wasps() {
        int count=0;
        for (auto* u:actions.Own("uua0101"))
            if (!u->mBeingBuilt && u->mPosition.x<510) ++count;
        return count;
    }
    void Prepare() {
        game.BuyAir({{"UAB_TRAINING1",3},{"UAB_TRAINING2",4},{"UAB_BUILDCOST",3},{"UAB_BUILDTIME",3}},12);
        Focus(Airfield()->mPosition);
        auto& factory=*Airfield();
        actions.Select(factory);
        for (int i=0;i<14;++i) production.Queue(factory,"uua0101");
        for (int i=0;i<22;++i) production.Queue(factory,"uua0103");
        for (int i=0;i<8;++i) production.Queue(factory,"uua0101");
        TrainArmor();
        Focus(Airfield()->mPosition);
        for (int i=0;i<240 && Wasps()<10;++i) actions.Wait(10);
        game.SelectGroup("uua0101");
        actions.Wheel(-3);
        gpg::Vector3 patrol{445,0,369};
        patrol.y=view.sim.mMap->SurfaceHeight(patrol.x,patrol.z);
        actions.RightClick(patrol,RULEUCC_Move);
        actions.Wait(430);
        std::printf("off base western patrol %zu fighters tick %d\n",actions.Own("uua0101").size(),view.sim.mTick);
    }
    void Launch() {
        Focus(Airfield()->mPosition);
        // Replace casualties through the production bar before the
        // next sortie. A complete flight can be lost over the west.
        const int needed=12-game.Ready();
        if (needed>0) {
            auto& factory=*Airfield();
            actions.Select(factory);
            for (int i=0;i<needed;++i) production.Queue(factory,"uua0103");
            std::printf("off base replacements %d tick %d\n",needed,view.sim.mTick);
        }
        for (int i=0;i<280 && game.Ready()<12;++i) actions.Wait(10);
        Require(game.Ready()>0,"Off Base western reinforcements");
        std::printf("off base launch %d ready tick %d\n",game.Ready(),view.sim.mTick);
        game.SelectGroup("uua0103");
        actions.Wheel(-3);
    }
    // Retarget only on actual objective progress. A raid stops if the
    // selected units have all died or the target survived the deadline.
    void AttackMarked(std::size_t index,const char* field,const char* priority,int limit) {
        auto& goal=*view.objectives.items.at(index);
        while (goal.complete=="incomplete" && !view.orders.Selected().empty()) {
            auto before=goal.progress;
            game.Strike(field,priority);
            for (int t=0;t<limit && before==goal.progress && !view.orders.Selected().empty();++t)
                actions.step();
            std::printf("off base %s %s tick %d selected %zu\n",field,goal.progress.c_str(),
                        view.sim.mTick,view.orders.Selected().size());
            if (before==goal.progress) break;
        }
    }
    void EconomicMeltdown() {
        auto& goal=*view.objectives.items.at(4);
        for (int flight=0;flight<5 && goal.complete=="incomplete";++flight) {
            Launch();
            AttackMarked(4,"SecondaryEconUnits","",1600);
        }
        Require(goal.complete=="complete" && goal.progress=="(4/4)","Economic Meltdown");
    }
    UserUnit* WesternDefense() {
        UserUnit* tower=nullptr;
        for (auto& entry:view.orders.entities) {
            auto* u=dynamic_cast<UserUnit*>(entry.second);
            if (!u || u->mDead || !u->mBlueprint || ((u->mId.value>>20)&255u)!=1) continue;
            auto p=u->mPosition;
            if (p.x<375 || p.x>492 || p.z<298 || p.z>411) continue;
            if (u->mBlueprint->mBlueprintId=="ucb0202") return u;
            if (u->mBlueprint->mBlueprintId=="ucb0101" && (!tower || u->mId.value<tower->mId.value)) tower=u;
        }
        return tower;
    }
    void SecureWest() {
        for (int pass=0;pass<10;++pass) {
            if (!WesternDefense()) break;
            if (view.orders.Selected().empty()) Launch();
            auto* target=WesternDefense();
            if (!target) break;
            const auto id=target->mId;
            auto p=target->mPosition;
            std::printf("off base western defense %u %.1f %.1f tick %d\n",id.value,p.x,p.z,view.sim.mTick);
            actions.RightClick(p,RULEUCC_Attack);
            for (int t=0;t<1250 && !view.orders.Selected().empty();++t) {
                auto* u=view.receiver.FindUnit(id);
                if (!u || u->mDead) break;
                actions.step();
            }
        }
        Require(!WesternDefense(),"Off Base western defenses");
    }
    void Claim(const char* marker) {
        auto deposit=actions.Position(std::string("Scenario.MasterChain._MASTERCHAIN_.Markers['")+marker+"'].position");
        // Maddox is already on the west side. The inherited engineers
        // would have to pass through the enemy's southern attack route.
        auto& builder=actions.commander;
        const auto id=builder.mId;
        Focus(builder.mPosition);
        if (!view.driver.mSelection.Contains(id.value)) actions.Select(builder);
        actions.Wheel(-2);
        production.Place(builder,"uub0701",deposit);
        auto finished=[&] {
            for (auto* u:actions.Own("uub0701")) {
                auto p=u->mPosition;
                if (!u->mBeingBuilt && std::abs(p.x-deposit.x)<.2f && std::abs(p.z-deposit.z)<.2f) return true;
            }
            return false;
        };
        for (int i=0;i<420 && !finished();++i) {
            actions.Wait(10);
            auto* u=view.receiver.FindUnit(id);
            Require(u && u==&builder && !u->mDead && u->mBlueprint &&
                    u->mBlueprint->mBlueprintId==level.commander,"Off Base construction commander");
        }
        Require(finished(),"Off Base western extractor");
        std::printf("off base claimed %s tick %d\n",marker,view.sim.mTick);
    }
    void TrainArmor() {
        // The second part unlocks the Rock Head and transfers Coleman's
        // three factories. Build the ground force while attacking west.
        Focus({655,79,679});
        const auto factories=actions.Own("uub0001");
        Require(factories.size()==3,"Off Base inherited factories");
        for (auto* factory:factories) {
            actions.Select(*factory);
            std::printf("off base armor factory %u at %.1f %.1f tick %d\n",factory->mId.value,
                        factory->mPosition.x,factory->mPosition.z,view.sim.mTick);
            for (int i=0;i<14;++i) production.Queue(*factory,"uul0101");
        }
    }

    void Assault() {
        // The air factories at the west of the enemy base are ringed
        // with anti-air towers. Send the tanks up from Coleman's base.
        Focus({655,79,679});
        Require(game.SelectGroup("uul0101",true)>1,"Off Base armor selection");
        actions.Wheel(-3);
        AttackMarked(3,"P2_PrimaryObjectiveFactories","ucb0002",3000);
        auto& goal=*view.objectives.items.at(3);
        Require(goal.complete=="complete" && goal.progress=="(5/5)","Base of Operations");
    }
    void Play(stockcampaign::LaunchHost& host,const stocktutorial::Click& click) {
        host.Script(R"lua(
            local uef=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign').UEF
            assert(uef.SC2_CA_U01.allPrimary)
            assert(not uef.SC2_CA_U02 or not uef.SC2_CA_U02.allPrimary)
            assert(not uef.SC2_CA_U03 or not uef.SC2_CA_U03.allPrimary)
        )lua");
        Prepare();
        EconomicMeltdown();
        SecureWest();
        // Both extractors must exist at once. Cross the exposed
        // northern site first, then build the southern one on return.
        Claim("Mass 09");
        Claim("Mass 08");
        auto& list=view.objectives.items;
        for (int i=0;i<500 && list.size()<6;++i) actions.step();
        Require(list.size()==6 && list.back()->complete=="complete" &&
                list.back()->title.find("<LOC SCENARIO_0436>")==0,"Economic Opportunist");
        Script(game.S,"assert(ScenarioInfo.H1_obj10 and not ScenarioInfo.S2_obj10.Active and ScenarioInfo.M2_obj10.Active)");
        std::printf("off base Economic Opportunist tick %d\n",view.sim.mTick);
        // Return to the plateau before the counterattack. Reinforce
        // the three tank groups while the commander moves to safety.
        Require(view.driver.mSelection.Contains(actions.commander.mId.value),"Off Base commander still selected");
        actions.RightClick(actions.Marker("INTRONIS_Transport_Group_Formup_01"),RULEUCC_Move);
        TrainArmor();
        for (int count=0;count<325;++count) {
            int ready=0;
            for (auto* tank:actions.Own("uul0101")) if (!tank->mBeingBuilt) ++ready;
            if (ready>=81) break;
            actions.Wait(10);
        }
        stocktutorial::Completion completion(host,production);
        Assault();
        bool boarding=false;
        for (int i=0;i<1500 && !host.dialog.IsOpen();++i) {
            actions.step();
            if (!boarding && Read(game.S,R"lua(
                return ScenarioInfo.ExitTransport and ScenarioInfo.PLAYER_CDR:IsUnitState('Attached')
                    and 'yes' or 'no'
            )lua")=="yes") {
                boarding=true;
                std::printf("off base extraction tick %d\n",view.sim.mTick);
            }
        }
        Require(boarding,"Off Base extraction transport");
        completion.Check(click,"SC2_CA_U02","SC2_CA_U03");
        std::printf("off base victory SC2_CA_U02 tick %d goals %zu\n",view.sim.mTick,list.size());
        Script(view.L,R"lua(
            local result=playerSync.operation
            assert(result.opKey=='SC2_CA_U02' and result.campaignID=='UEF' and result.difficulty==2)
            local campaign=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign')
            local entry=campaign.UEF.SC2_CA_U02
            assert(entry.success and entry.allPrimary and entry.allSecondary)
            assert(entry[2].allPrimary and entry[2].allSecondary and entry[2].ScoreSummary)
        )lua");
        auto& catalog=host.catalog;
        catalog.Activate(true);
        Require(catalog.menu && catalog.menu->visible,"Off Base campaign catalog");
        auto* next=catalog.menu->Find("progress_sc2_ca_u03");
        auto* later=catalog.menu->Find("progress_sc2_ca_u04");
        std::printf("off base menu %s U03 %d U04 %d\n",catalog.operation.c_str(),int(next && next->enabled),
                    int(later && later->enabled));
        Require(catalog.operation=="SC2_CA_U03" && catalog.completed.count("SC2_CA_U03") &&
                !catalog.completed.count("SC2_CA_U04") &&
                next && next->enabled && later && !later->enabled,"Off Base U03 availability");
        catalog.Shutdown();
        std::puts("off base unlocked SC2_CA_U03");
    }
};
} // namespace stockoffbase
