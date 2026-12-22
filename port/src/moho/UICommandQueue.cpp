#include "UICommandGraph.h"
#include "SpatialTree.h"
#include "CommandStyles.h"

namespace Moho {
namespace {
bool StartsLoop(UserCommand& cmd,const UserEntityMap& entities) {
    switch (cmd.Type()) {
    case UNITCOMMAND_Attack:
    case UNITCOMMAND_FormAttack:
        return cmd.Target(entities).type==STITARGET_Position;
    case UNITCOMMAND_Guard:
    case UNITCOMMAND_Patrol:
    case UNITCOMMAND_FormPatrol:
        return true;
    default:
        return false;
    }
}
} // namespace

const CommandWaypoint* UICommandGraph::FindOrigin(UserCommand& cmd) const {
    auto it=mOrigins.find(&cmd);
    return it==mOrigins.end()?nullptr:&it->second;
}

void UICommandGraph::LoadStyles(const CommandTextures& textures) {
    ReadCommandStyles(mStyles,mOrders.view.lua,textures);
}

void UICommandGraph::ClearEdges() {
    mEdges.clear();
    mLines.clear();
    for (auto& [cmd,node]:mWaypoints) {
        node.incoming.ResetStorage();
        node.outgoing.ResetStorage();
    }
    for (auto& [cmd,node]:mOrigins) {
        node.incoming.ResetStorage();
        node.outgoing.ResetStorage();
        node.position={};
        node.weight=0;
    }
}

void UICommandGraph::Connect(CommandWaypoint& from,CommandWaypoint& to,bool highlighted) {
    auto& edge=mEdges[{&from,&to}];
    if (!edge.dest) {
        edge.source=&from;
        edge.dest=&to;
        auto* link=&edge;
        from.outgoing.InsertRange(from.outgoing.end(),&link,&link+1);
        to.incoming.InsertRange(to.incoming.end(),&link,&link+1);
        if (auto* cmd=to.command.Get()) {
            auto type=unsigned(cmd->Type());
            if (type<mStyles.size()) mLines.Append(mStyles[type].line,edge);
        }
    }
    ++edge.count;
    edge.highlighted=highlighted;
    edge.width=LineWidth(edge.count);
}

void UICommandGraph::AddQueue(UserUnit& unit,UserCommandQueue* queue,unsigned hoveredId) {
    if (!queue) return;
    auto& commands=queue->Commands();
    if (commands.empty() || unit.HasState(0x25)) return;
    // Units with the same first order share a moving queue origin. The key
    // is the first order even when it has no visible waypoint of its own.
    auto& origin=mOrigins[commands[0].Get()];
    origin.position=origin.position+unit.mPosition;
    origin.weight+=1;
    auto* hover=dynamic_cast<UserUnit*>(mOrders.cursorTarget.Get());
    bool highlighted=false;
    for (auto& link:commands) {
        auto* cmd=link.Get();
        if (!cmd) continue;
        if ((hover && cmd->Members(mOrders.entities).count(hover)) ||
            unsigned(cmd->mConstant.mId)==hoveredId) {
            highlighted=true;
            break;
        }
    }
    auto* previous=&origin;
    CommandWaypoint* loop=nullptr;
    auto prior=UNITCOMMAND_None;
    for (auto& link:commands) {
        auto* cmd=link.Get();
        if (!cmd) continue;
        auto type=cmd->Type();
        constexpr std::uint64_t hidden=0xb600003eaULL;
        if (unsigned(type)<64 && ((hidden>>unsigned(type))&1)) continue;
        auto& node=Track(*cmd);
        if (node.weight==0) {
            node.position=cmd->Target(mOrders.entities).Position();
            node.weight=1;
        }
        node.terminal=false;
        if (prior!=UNITCOMMAND_None && prior!=type) previous->terminal=true;
        prior=type;
        node.source=previous->Position();
        if (!loop && StartsLoop(*cmd,mOrders.entities)) loop=&node;
        if (node.id==hoveredId) highlighted=false;
        Connect(*previous,node,highlighted);
        previous=&node;
    }
    previous->terminal=true;
    if (loop && previous!=loop) Connect(*previous,*loop,highlighted);
}

void UICommandGraph::Collect(unsigned hoveredId) {
    ClearEdges();
    if (!scene) return;
    gpg::fastvector_n<void*,100> hits;
    scene->Query(0x100,hits);
    for (auto* hit:hits) {
        auto* unit=dynamic_cast<UserUnit*>(static_cast<UserEntity*>(hit));
        if (!unit || unit->HasCategory(mOrders.rules,"INSIGNIFICANTUNIT")) continue;
        AddQueue(*unit,unit->mQueue.get(),hoveredId);
        if (unit->HasCategory(mOrders.rules,"FACTORY") && !unit->HasCategory(mOrders.rules,"MOBILE"))
            AddQueue(*unit,unit->mFactoryQueue.get(),hoveredId);
    }
}
} // namespace Moho
