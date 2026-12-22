#include "UICommandGraph.h"
#include "D3DFont.h"
#include "BoundsReflect.h"
#include "NavigationGoal.h"
#include "SpatialTree.h"
#include "STIMap.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho {
UICommandGraph::UICommandGraph(UserOrderContext& orders,UserWorldView& view,
                                WorldOrderServices& services)
    : mOrders(orders),mView(view),mServices(services) {}

CommandWaypoint& UICommandGraph::Track(UserCommand& command) {
    auto& node=mWaypoints[&command];
    if (node.command.Get()!=&command) {
        node=CommandWaypoint{};
        node.id=unsigned(command.mConstant.mId);
        node.command.Set(&command);
    }
    return node;
}

CommandWaypoint* UICommandGraph::Find(UserCommand& command) {
    auto it=mWaypoints.find(&command);
    if (it==mWaypoints.end() || it->second.command.Get()!=&command) return nullptr;
    return &it->second;
}

void UICommandGraph::Cancel(unsigned id) {
    auto* cmd=mOrders.commands.Find(id);
    auto* node=cmd ? Find(*cmd):nullptr;
    if (!node) return;
    node->position=cmd->Target(mOrders.entities).Position();
    node->weight=1;
    node->dragging=false;
}

void UICommandGraph::Retarget(UserCommand& cmd,UserEntity& original,gpg::Vector3 p) {
    if (!scene) return;
    gpg::fastvector_n<void*,100> hits;
    scene->Query(0x100,hits);
    UserEntity* closest=nullptr;
    float distance=std::numeric_limits<float>::infinity();                    // 0x108a3b0
    for (auto* hit:hits) {
        auto* candidate=static_cast<UserEntity*>(hit);
        if (!candidate || candidate->mDead) continue;
        auto* unit=dynamic_cast<UserUnit*>(candidate);
        if (unit && cmd.Contains(*unit)) continue;
        if (((original.mId.value^candidate->mId.value)>>20)&255) continue;
        float x=p.x-candidate->mPosition.x,z=p.z-candidate->mPosition.z;
        auto d=std::sqrt(double(x*x+z*z));
        if (distance>d) {
            distance=float(d);
            closest=candidate;
        }
    }
    if (closest) {
        UserCommandTarget target;
        target.type=STITARGET_Entity;
        target.entity.Set(closest);
        mOrders.SetTarget(cmd,target);
    }
}

void UICommandGraph::Move(unsigned id,const gpg::Vector3& position,bool finish) {
    auto* cmd=mOrders.commands.Find(id);
    if (!cmd || !HasCoordinates(position)) return;
    if (auto* node=Find(*cmd)) {
        node->position=position;
        node->weight=1;
        // The first sample activates dragging. A subsequent sample checks
        // whether this is a build that can still be moved in the queue.
        if (node->dragging && cmd->Type()==UNITCOMMAND_BuildMobile) {
            bool started=false;
            for (auto& member:cmd->Members(mOrders.entities)) {
                auto* u=dynamic_cast<UserUnit*>(member.second.Get());
                if (u && u->mQueue && u->mQueue->First()==cmd) {
                    started=true;
                    break;
                }
            }
            if (started) node->valid=false;
            else {
                auto* bp=cmd->mConstant.mBlueprint;
                auto* unit=bp?bp->AsUnit():nullptr;
                if (!unit) return;
                BuildSite site{};
                node->valid=mView.CanBuild(mServices,*unit,{position.x,position.z},site,cmd) ||
                            !mServices.checkPlacement;
            }
        }
        node->dragging=!finish;
        if (!node->valid && finish) return;
    }
    if (!finish || !mServices.map) return;
    auto p=position;
    const auto& area=mServices.map->PlayableArea();
    p.x=std::max(float(area.x0+1),std::min(float(area.x1-1),p.x));
    p.z=std::max(float(area.y0+1),std::min(float(area.y1-1),p.z));
    if (auto* target=cmd->Target(mOrders.entities).Entity()) {                // 0xa23a70
        Retarget(*cmd,*target,p);
        return;
    }
    if (cmd->Type()==UNITCOMMAND_BuildMobile && cmd->mConstant.mBlueprint) {
        const auto& fp=cmd->mConstant.mBlueprint->mFootprint;
        p=fp.Center(*mServices.map,FootprintCell(fp,p));
    }
    UserCommandTarget target;
    target.type=STITARGET_Position;
    target.position=p;
    mOrders.SetTarget(*cmd,target);
}
} // namespace Moho
