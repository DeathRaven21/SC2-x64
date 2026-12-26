#pragma once
#include "stock_tutorial_end.h"
#include "../src/moho/ResearchView.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace stockcampaign {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

inline std::string Read(lua_State* L,const std::string& expr) {
    Require(!gpg::LoadLuaChunk(L,expr.c_str(),"@campaign-order") &&
            !lua_pcall(L,0,1,0) && lua_isstring(L,-1),"campaign order observation");
    std::string result=lua_tostring(L,-1);
    lua_pop(L,1);
    return result;
}

struct CampaignOrders {
    stocktutorial::Orders& actions;
    const char* label;
    stockworld::Session& view=actions.view;
    lua_State* S=view.sim.mLua;
    stocktutorial::Production production{actions};

    auto& Hover(draw::Point2 pixel) {
        MauiEvent mouse;
        mouse.type=MET_MouseMotion;
        mouse.x=std::lround(pixel.x);
        mouse.y=std::lround(pixel.y);
        actions.viewport.cursor.viewDistance=actions.Camera().Distance();
        actions.viewport.HandleEvent(mouse);
        return actions.viewport.cursor.current;
    }

    // Several units can overlap on screen when they leave the factory.
    // Double-click a visible member of the required type.
    std::size_t SelectGroup(const char* blueprint,UserUnit* preferred=nullptr) {
        auto units=actions.Own(blueprint);
        Require(!units.empty(),"campaign unit group unavailable");
        auto& camera=actions.Camera();
        std::vector<EntId> ids;
        for (auto* u:units)
            if (!u->mBeingBuilt) ids.push_back(u->mId);
        if (preferred) {
            auto p=std::find_if(ids.begin(),ids.end(),[&](EntId v) { return v.value==preferred->mId.value; });
            if (p!=ids.end()) std::rotate(ids.begin(),p,p+1);
        }
        for (auto id:ids) {
            auto* u=view.receiver.FindUnit(id);
            if (!u || u->mDead) continue;
            actions.Aim(u->mPosition);
            // A moving target may have left the view during a drag.
            u=view.receiver.FindUnit(id);
            if (!u || u->mDead) continue;
            auto pixel=camera.Project(u->mPosition);
            if (pixel.x<=200 || pixel.x>=1080 || pixel.y<=145 || pixel.y>=575) continue;
            if (Hover(pixel).target.Get()!=u) continue;
            actions.Select(*u,true);
            auto selected=view.orders.Selected().size();
            Require(selected>0,"campaign empty group");
            std::printf("%s group %s %zu selected tick %d\n",label,blueprint,selected,view.sim.mTick);
            return selected;
        }
        throw std::runtime_error(std::string("no visible unit in group ")+blueprint);
    }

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
    gpg::Vector3 Deposit(const char* marker) {
        return actions.Position(std::string("Scenario.MasterChain._MASTERCHAIN_.Markers['")+marker+"'].position");
    }
    int Ready(const char* blueprint) {
        int count=0;
        for (auto* unit:actions.Own(blueprint))
            if (!unit->mBeingBuilt) ++count;
        return count;
    }
    void Buy(const char* id,int cost) {
        auto funds=std::string("return ArmyBrains[1]:GetEconomyStored('RESEARCH')>=")+std::to_string(cost)+
            " and 'yes' or 'no'";
        for (int i=0;i<350 && Read(S,funds)!="yes";++i) actions.Wait(10);
        ui::ResearchView tech(view.L,view.orders,production.painter);
        if (!tech.Load(1280,720)) throw std::runtime_error(tech.Error());
        auto click=[&](const char* key) {
            auto* node=tech.Find(key);
            if (!node || !node->enabled)
                throw std::runtime_error(std::string("campaign research control unavailable: ")+key);
            auto rect=node->rect;
            auto* hit=tech.At((rect.x0+rect.x1)/2,(rect.y0+rect.y1)/2);
            Require(hit==node,"campaign research hit");
            if (!tech.Click(*hit)) throw std::runtime_error(tech.Error());
        };
        if (!tech.Toggle(true)) throw std::runtime_error(tech.Error());
        const char* tab;
        const char* button;
        switch (id[1]) {
        case 'A': tab="AIR"; button="rb_air"; break;
        case 'L': tab="LAND"; button="rb_land"; break;
        case 'S': tab="NAVAL"; button="rb_naval"; break;
        case 'B': tab="STRUCTURES"; button="rb_structures"; break;
        case 'C': tab="COMMANDER"; button="rb_commander"; break;
        default: throw std::runtime_error("unsupported campaign research category");
        }
        if (tech.Group()!=tab) click(button);
        Require(tech.Open() && tech.Group()==tab && tech.Available()>=cost,"campaign research funds");
        click(id);
        Require(tech.LastPurchase(),"campaign research purchase");
        tech.Close();
        actions.Wait(12);
        auto check=std::string("assert(ArmyBrains[1]:HasResearched('")+id+"'))";
        Script(S,check.c_str());
        std::printf("%s research %s tick %d\n",label,id,view.sim.mTick);
    }
    // Track only current contacts. A unit can move or disappear during a camera drag.
    bool AttackContact(const char* id,int army=-1,float z0=0,float z1=0,
                       float radius=0) {
        UserUnit* target=nullptr;
        for (auto& entry:view.orders.entities) {
            auto* u=dynamic_cast<UserUnit*>(entry.second);
            if (!u || u->mDead || !u->mBlueprint || u->mBlueprint->mBlueprintId!=id) continue;
            if (army>=0 && int((u->mId.value>>20)&255u)!=army) continue;
            if (z1>z0 && (u->mPosition.z<z0 || u->mPosition.z>z1)) continue;
            if (!target || target->mId.value>u->mId.value) target=u;
        }
        if (!target || view.orders.Selected().empty()) return false;
        const auto entity=target->mId;
        actions.Aim(target->mPosition);
        target=view.receiver.FindUnit(entity);
        if (!target || target->mDead || view.orders.Selected().empty()) return false;
        auto pos=target->mPosition;
        // At high unit density a flyover can obscure the center of a
        // target. Every offset still has to hit the requested unit.
        const int probes=radius>0?17:1;
        for (int k=0;k<probes;++k) {
            auto point=pos;
            if (k) {
                const float angle=(k-1)*.78539816f;
                const float offset=k<=8?radius*.5f:radius;
                point.x+=offset*std::cos(angle);
                point.z+=offset*std::sin(angle);
            }
            auto pixel=actions.Camera().Project(point);
            if (radius>0 && (pixel.x<=200 || pixel.x>=1080 || pixel.y<=145 || pixel.y>=575)) continue;
            const auto& hover=Hover(pixel);
            if (!hover.valid || hover.target.Get()!=target) continue;
            actions.RightClick(point,RULEUCC_Attack);
            std::printf("%s attack %s at %.1f %.1f tick %d\n",label,id,pos.x,pos.z,view.sim.mTick);
            return true;
        }
        return false;
    }
    void Deploy(const char* id,float x,float z,bool terrain=false,const char* target=nullptr) {
        auto group=actions.Own(id);
        Require(Ready(id)>0,"campaign escort availability");
        // At the map edge the camera clamp can leave the first unit
        // behind the HUD. Double-click an interior member of the same
        // group when the first one lies against that edge.
        auto area=actions.Camera().playable;
        auto margin=[&](auto* unit) {
            auto p=unit->mPosition;
            return std::min({p.x-area.x0,area.x1-p.x,p.z-area.y0,area.y1-p.z});
        };
        auto* anchor=group.front();
        if (margin(anchor)<10.f || anchor->mBeingBuilt) {
            for (auto* unit:group) {
                if (!unit->mBeingBuilt && (anchor->mBeingBuilt || margin(unit)>margin(anchor)))
                    anchor=unit;
            }
        }
        auto preferred=anchor->mId;
        Focus(anchor->mPosition);
        SelectGroup(id,view.receiver.FindUnit(preferred));
        actions.Wheel(-3);
        if (target && AttackContact(target)) return;
        MoveSelected(id,x,z,terrain);
    }
    void MoveSelected(const char* id,float x,float z,bool terrain=false) {
        // If the requested point is under a unit, search the surrounding
        // ground for a clear destination before pressing the right button.
        for (int k=0;k<122;++k) {
            gpg::Vector3 p{x+float(k%3)*3.f,0,z+float(k/3)*3.f};
            if (k>=10) {
                float radius=8.f+8.f*((k-10)/16);
                float angle=float((k-10)%16)*.39269908f;
                p={x+radius*std::sin(angle),0,z+radius*std::cos(angle)};
                const auto area=actions.Camera().playable;
                if (p.x<=area.x0+2 || p.z<=area.y0+2 || p.x>=area.x1-2 || p.z>=area.y1-2) continue;
            }
            p.y=terrain?view.sim.mMap->TerrainSample(p.x,p.z):view.sim.mMap->SurfaceHeight(p.x,p.z);
            auto pixel=actions.Aim(p);
            const auto& hover=Hover(pixel);
            if (!hover.valid || hover.target.Get()) continue;
            actions.RightClick(p,RULEUCC_Move);
            std::printf("%s move %s %.0f %.0f tick %d\n",label,id,p.x,p.z,view.sim.mTick);
            return;
        }
        throw std::runtime_error(std::string("no clear patrol point for ")+id);
    }
};
} // namespace stockcampaign
