#pragma once
#include "stock_tutorial_view.h"
#include "../src/moho/UIWorldView.h"
#include "../src/moho/MauiFrameInput.h"
#include <algorithm>
#include <cmath>

namespace stocktutorial {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

// The first variant of each instruction is the PC text. Resolve the
// supplied label and fallback text in the same locale as the user UI.
inline std::string Instruction(stockworld::Session& view,const char* operation,const char* field) {
    auto* L=view.sim.mLua;
    const auto expr=std::string("return import('/maps/")+operation+"/"+operation+"_OpStrings.lua')."+field+"[1]";
    Require(!gpg::LoadLuaChunk(L,expr.c_str(),"@tutorial") &&
            !lua_pcall(L,0,1,0) && lua_isstring(L,-1),"missing PC instruction");
    auto result=LOC(view.L,lua_tostring(L,-1));
    lua_pop(L,1);
    return result;
}

struct Orders {
    stockworld::Session& view;
    CUIWorldView& viewport;
    UserUnit& commander;
    std::function<void()> step;
    std::function<void(int,int)> drag;
    std::function<void(unsigned,const char*,const char*,const char*)> lesson;
    std::function<bool(const char*)> tip;
    auto& Camera() { return viewport.CurrentCamera(); }
    void Wait(int ticks) {
        for (int i=0;i<ticks;++i) step();
    }
    gpg::Vector3 Position(const std::string& expr) {
        auto* L=view.sim.mLua;
        auto code="return "+expr;
        Require(!gpg::LoadLuaChunk(L,code.c_str(),"@position") &&
                !lua_pcall(L,0,1,0) && lua_istable(L,-1),"tutorial position");
        auto point=SCR_ReadVector3(LuaObject(L,-1));
        lua_pop(L,1);
        return point;
    }
    gpg::Vector3 Marker(const std::string& name) {
        return Position("Scenario.MasterChain._MASTERCHAIN_.Markers."+name+".position");
    }
    void Wheel(int steps) {
        MauiEvent wheel;
        wheel.type=MET_WheelRotation;
        wheel.x=640;
        wheel.y=360;
        wheel.wheelDelta=120;
        wheel.wheelRotation=steps*120;
        viewport.HandleEvent(wheel);
        Wait(12);
    }
    draw::Point2 Aim(gpg::Vector3 point) {
        for (int i=0;i<18;++i) {
            auto pixel=Camera().Project(point);
            if (pixel.x>200 && pixel.x<1080 && pixel.y>145 && pixel.y<575) return pixel;
            auto old=Camera().Focus();
            drag(std::clamp(int(640-pixel.x),-260,260),std::clamp(int(360-pixel.y),-260,260));
            Wait(5);
            // At a playable boundary a drag can leave the target behind
            // the HUD. Tighten the view to move the boundary inwards.
            auto moved=Camera().Focus();
            if (Camera().Distance()>175 && std::hypot(moved.x-old.x,moved.z-old.z)<.1f)
                Wheel(1);
        }
        throw std::runtime_error("tutorial camera could not see target");
    }
    void RightClick(gpg::Vector3 point,ERuleBPUnitCommandCaps expected) {
        auto pixel=Aim(point);
        viewport.cursor.viewDistance=Camera().Distance();
        MauiEvent mouse;
        mouse.x=std::lround(pixel.x);
        mouse.y=std::lround(pixel.y);
        mouse.type=MET_MouseMotion;
        viewport.HandleEvent(mouse);
        mouse.type=MET_ButtonPress;
        mouse.keyCode=3;
        mouse.modifiers=32;
        viewport.HandleEvent(mouse);
        auto& hit=viewport.cursor.current;
        Require(hit.valid && viewport.input.context.event.action==expected,"tutorial context order");
        mouse.type=MET_ButtonRelease;
        mouse.modifiers=0;
        viewport.HandleEvent(mouse);
    }
    void Move() {
        Require(view.driver.mSelection.Contains(commander.mId.value),"tutorial lost commander selection");
        const auto marker=Marker("Move_Markers_03");
        Wheel(-4);
        RightClick(marker,RULEUCC_Move);
        auto& item=*view.objectives.items.at(5);
        bool multi=false;
        for (int i=0;i<900 && item.complete=="incomplete";++i) {
            step();
            if (!i) {
                auto* order=commander.mQueue->First();
                Require(order && (order->Type()==UNITCOMMAND_FormMove || order->Type()==UNITCOMMAND_Move),
                        "tutorial move queue");
            }
            // The second area trigger teaches drag selection en route.
            // It has its own prompt before the attack assignment.
            if (tip("TUT01_Multiselect_UI")) {
                Require(!multi,"repeated selection hint");
                multi=true;
            }
        }
        auto p=commander.mPosition;
        // MOVE_TRIGGER_03 from SC2_CA_TUT_01_save.lua, before the
        // subsequent cinematic warps the actor to the last arrow.
        Require(item.complete=="complete" && multi && p.x>=364.956f && p.x<=412.86f &&
                p.z>=654.177f && p.z<=684.534f,"tutorial exit gate");
        std::printf("tutorial gate %d at %.1f %.1f\n",view.sim.mTick,p.x,p.z);
        lesson(7,"<LOC SCENARIO_0523>","(0/3)","TUT01_Obj_CommandsAttack_UI");
    }
    void Attack() {
        auto& item=*view.objectives.items.at(6);
        Script(view.sim.mLua,R"lua(
            assert(not ScenarioInfo.Obj_CommandsMove.Active and ScenarioInfo.Obj_CommandsAttack.Active)
            assert(table.getsize(ScenarioInfo.Attack_Structures)==3)
        )lua");
        for (int i=1;i<=3;++i) {
            auto target="ScenarioInfo.Attack_Structures["+std::to_string(i)+"]";
            RightClick(Position(target+":GetPosition()"),RULEUCC_Attack);
            step();
            auto* order=commander.mQueue->First();
            Require(order && order->Type()==UNITCOMMAND_Attack,"tutorial attack queue");
            auto expected="("+std::to_string(i)+"/3)";
            for (int t=0;t<750 && item.progress!=expected;++t) step();
            Require(item.progress==expected,"tutorial attack progress");
            Script(view.sim.mLua,("assert("+target+":IsDead())").c_str());
            std::printf("tutorial generator %d destroyed tick %d\n",i,view.sim.mTick);
        }
        Require(item.complete=="complete","tutorial structures");
        lesson(8,"<LOC SCENARIO_0527>","(0/1)","TUT02_Obj_Capture_UI");
        Script(view.sim.mLua,R"lua(
            assert(not ScenarioInfo.Obj_CommandsAttack.Active and ScenarioInfo.Obj_Capture.Active)
            assert(ScenarioInfo.CAPTURE_UNIT and not ScenarioInfo.CAPTURE_UNIT:IsDead())
        )lua");
    }
    void Capture() {
        auto& item=*view.objectives.items.at(7);
        auto point=Position("ScenarioInfo.CAPTURE_UNIT:GetPosition()");
        auto pixel=Aim(point);
        // The shipped key map binds C to StartCommandMode order RULEUCC_Capture.
        auto& keys=UIKeyMap::Get();
        keys.Clear();
        view.keyboard.Bind(view.L);
        Require(keys.Initialize(view.L) && keys.Parse("C")=='C',"tutorial key map");
        MauiKeyEvent key{MET_Char,KeycodeMSWToMaui('C'),'C',false,false,false};
        keys.HandleKey(key,0);
        keys.Clear();
        Require(GetUserCommandMode(view.L).name=="order","tutorial capture hotkey");
        viewport.cursor.viewDistance=Camera().Distance();
        MauiEvent mouse;
        mouse.x=std::lround(pixel.x);
        mouse.y=std::lround(pixel.y);
        mouse.type=MET_MouseMotion;
        viewport.HandleEvent(mouse);
        mouse.type=MET_ButtonPress;
        mouse.keyCode=1;
        mouse.modifiers=8;
        Require(viewport.HandleEvent(mouse) && viewport.cursor.current.target.Get() &&
                viewport.input.primary.event.action==RULEUCC_Capture,"tutorial capture target");
        mouse.type=MET_ButtonRelease;
        mouse.modifiers=0;
        viewport.HandleEvent(mouse);
        step();
        auto* order=commander.mQueue->First();
        Require(order && order->Type()==UNITCOMMAND_Capture,"tutorial capture queue");
        for (int i=0;i<900 && item.complete=="incomplete";++i) step();
        Require(item.complete=="complete" && item.progress=="(1/1)","tutorial capture objective");
        std::printf("tutorial warehouse captured tick %d\n",view.sim.mTick);
        lesson(9,"<LOC SCENARIO_0531>","(0/13)","TUT01_Multiselect2_UI");
        Require(Own("scb2301").size()==1,"tutorial warehouse ownership");
    }
    std::vector<UserUnit*> Own(const char* blueprint) {
        std::vector<UserUnit*> result;
        for (auto& entry:view.orders.entities) {
            auto* u=dynamic_cast<UserUnit*>(entry.second);
            if (!u || u->mDead || !u->mBlueprint || ((u->mId.value>>20)&255u)!=view.view.army) continue;
            if (u->mBlueprint->mBlueprintId==blueprint) result.push_back(u);
        }
        std::sort(result.begin(),result.end(),[](auto* a,auto* b) {return a->mId.value<b->mId.value;});
        return result;
    }
    void Select(UserUnit& unit,bool similar=false,bool shift=false) {
        Aim(unit.mPosition);
        auto pixel=Camera().Project(unit.mPosition);
        viewport.cursor.viewDistance=Camera().Distance();
        MauiEvent mouse;
        mouse.x=std::lround(pixel.x);
        mouse.y=std::lround(pixel.y);
        mouse.type=MET_MouseMotion;
        viewport.HandleEvent(mouse);
        auto* hit=dynamic_cast<UserUnit*>(viewport.cursor.current.target.Get());
        Require(hit==&unit,"tutorial unit target");
        mouse.keyCode=1;
        mouse.modifiers=8|unsigned(shift);
        mouse.type=MET_ButtonPress;
        Require(viewport.HandleEvent(mouse) && viewport.input.SelectionDrag(),"tutorial unit press");
        mouse.modifiers=unsigned(shift);
        mouse.type=MET_ButtonRelease;
        Require(viewport.HandleEvent(mouse) && !viewport.input.SelectionDrag() &&
                view.driver.mSelection.Contains(unit.mId.value),"tutorial unit selection");
        if (similar) {
            viewport.input.selection.visibleEntities=[this] { return view.receiver.Visible(Camera().View()); };
            mouse.type=MET_ButtonDClick;
            mouse.modifiers=8;
            Require(viewport.HandleEvent(mouse),"tutorial double-click");
            mouse.type=MET_ButtonRelease;
            mouse.modifiers=0;
            viewport.HandleEvent(mouse);
            viewport.input.selection.visibleEntities={};
        }
    }
    void Combat() {
        auto& item=*view.objectives.items.at(8);
        Script(view.sim.mLua,R"lua(
            assert(not ScenarioInfo.Obj_Capture.Active and ScenarioInfo.Obj_Combat.Active)
            assert(table.getsize(ScenarioInfo.Combat_EnemyObjectiveUnits)==13)
        )lua");
        const auto tanks=Own("uul0101");
        Require(!tanks.empty(),"tutorial friendly tanks");
        Select(*tanks.front(),true);
        auto selected=view.orders.Selected().size();
        Require(selected>1 && selected<=tanks.size(),"tutorial matching tanks");
        for (auto& pair:view.orders.Selected()) {
            auto* u=dynamic_cast<UserUnit*>(pair.second.Get());
            Require(u && std::find(tanks.begin(),tanks.end(),u)!=tanks.end(),"tutorial tank group");
        }
        Select(commander,false,true);
        Require(view.orders.Selected().size()==selected+1,"tutorial combined selection");
        auto point=Position("ScenarioInfo.Combat_EnemyObjectiveUnits[1]:GetPosition()");
        RightClick(point,RULEUCC_Attack);
        for (int i=0;i<1300 && item.complete=="incomplete";++i) step();
        Require(item.complete=="complete" && item.progress=="(13/13)","tutorial tank attack");
        std::printf("tutorial tank attack %zu selected with commander, 13 destroyed tick %d\n",selected,view.sim.mTick);
        lesson(10,"<LOC SCENARIO_0533>","(0/1)","TUT02_Obj_BuildFactory_UI");
        Script(view.sim.mLua,"assert(not ScenarioInfo.Obj_Combat.Active and ScenarioInfo.Obj_Build_Factory.Active)");
    }
};
} // namespace stocktutorial
