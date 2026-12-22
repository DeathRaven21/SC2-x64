#pragma once
#include "stock_world_input.h"
#include "../src/moho/UICommandDragger.h"

namespace stockroute {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

// Wrap the shipped hooks so a protected call that fails inside the stock
// module leaves an observable gap in the sequence.
constexpr const char* hooks=R"lua(
shift=true
seen={}
function world:DisableMarkers(x) seen.markers=x end
function world:ShowPings(x) seen.pings=x end
local graph=import('/lua/ui/game/commandgraph.lua')
local show,begin,finish=graph.OnCommandGraphShow,graph.OnCommandDragBegin,graph.OnCommandDragEnd
function graph.OnCommandGraphShow(v) show(v) seen.show=v end
function graph.OnCommandDragBegin() begin() seen.start=true end
function graph.OnCommandDragEnd(e,id) finish(e,id) seen.stop=id end
)lua";

inline void Run(Sim& sim,freshproduction::LocalClient& client) {
    stockworld::Session s(sim,client);
    s.Prepare(hooks);
    auto& unit=*s.receiver.FindUnit({0});
    s.Select(unit);
    Script(s.L,"assert(GetSelectedUnits()[1]==commander and not mode.GetCommandMode())");

    auto goal=unit.mPosition;
    goal.x+=8;
    auto target=s.Aim(goal);
    Require(!target.target.Get(),"move target occluded");
    auto& event=s.event;
    auto& input=s.input;
    event.keyCode=3;event.modifiers=33;
    Require(!input.Handle(event,target),"press move");
    event.type=MET_ButtonRelease;event.modifiers=1;
    Require(!input.Handle(event,target),"release move");
    auto* predicted=unit.mQueue->Last();
    Require(predicted && predicted->mPending && predicted->Type()==UNITCOMMAND_FormMove,
            "missing predicted route");
    int id=predicted->mConstant.mId;
    Script(s.L,"assert(issued and issued.CommandType=='FormMove');shift=false");

    auto& graph=input.CommandGraph();
    Script(s.L,"assert(seen.show)");
    Require(!graph.Dirty() && input.ActiveGraph().get()==&graph,"graph initialization");
    auto* node=graph.Find(*predicted);
    Require(node && node->incoming.size()==1 && node->incoming[0]->width==1,
            "missing command graph path");
    auto press=s.Aim(node->Position());
    Require(press.hoveredCommand==unsigned(id),"command graph hit");
    event.keyCode=1;
    Require(input.Handle(event,s.cursorState) && input.EditDrag(),"begin command edit");
    Script(s.L,"assert(seen.start)");

    auto dest=goal;
    dest.z+=4;
    auto motion=s.Aim(dest);
    event.type=MET_MouseMotion;
    Require(input.Handle(event,s.cursorState) && node->dragging,"preview route");
    Require(predicted->Target(s.orders.entities).Position().z==target.position.z,
            "simulation target updated before release");
    event.type=MET_ButtonRelease;event.modifiers=0;
    Require(input.Handle(event,s.cursorState) && !input.EditDrag() && !node->dragging,"release route");
    auto atGoal=[&](gpg::Vector3 p) {
        return std::hypot(motion.position.x-p.x,motion.position.z-p.z)<.1f;
    };
    Require(atGoal(predicted->Target(s.orders.entities).Position()),"new predicted destination");
    input.CloseGraph();
    Require(!input.ActiveGraph() && s.orders.refresh.expired(),"graph cleanup");
    Script(s.L,"assert(seen.show==false and seen.stop==0)");
    Require(!lua_gettop(s.L),"UI stack after route edit");

    auto& actor=stockskirmish::Actor(sim,0);
    bool queued=false,confirmed=false;
    for (int i=0;i<180;++i) {
        client.Advance();
        if (auto* front=actor.mCommandQueue->Front()) {
            Require(front->mConstant.mId==id && atGoal(front->mVariable.mTarget.mPosition),
                    "decoded route edit");
            queued=true;
        }
        if (auto* live=unit.mQueue->First();live && !live->mPending) {
            Require(live==s.db.Find(id) && atGoal(live->Target(s.orders.entities).Position()),
                    "route edit acknowledgement");
            confirmed=true;
        }
    }
    Require(queued && confirmed && !actor.mCommandQueue->Front() && !unit.mQueue->First() &&
            !s.db.Find(id) && !node->command.Get(),"edited route retirement");
    Require(std::hypot(motion.position.x-unit.mPosition.x,motion.position.z-unit.mPosition.z)<.5f,
            "edited route arrival");
    std::printf("route %d from %g %g to %g %g acknowledged and retired tick %d\n",
                id,goal.x,goal.z,dest.x,dest.z,sim.mTick);
}
} // namespace stockroute
