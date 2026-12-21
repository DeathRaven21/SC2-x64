#include "DebugGpNav.h"
#include "DebugCommandQueue.h"
#include "DebugNavField.h"
#include "HeightMap.h"
#include "NavigationConsole.h"
#include "NavigationGoal.h"
#include "NavigationManager.h"
#include "NeuralDebug.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimConsole.h"
#include "SimConsoleCommands.h"
#include "SimulationEnums.h"
#include "Unit.h"
#include "UnitNavigation.h"
#include "gpg/ByteString.h"
#include <algorithm>
#include <climits>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
using Draw=draw::DebugDraw;
using Color=Draw::Color;
using Text=gpg::ByteString;
bool Sentinel(SOCellPos p) { return p.x==-1 && p.z==-1; }
int Trunc(float x) { return x>=-0x1p31f && x<0x1p31f ? int(x):INT_MIN; }

int RouteId(const NavigationRoute& route) {
    auto* planned=dynamic_cast<const PlannedRoute*>(&route);
    return planned ? int(planned->Id()):0;
}
const NavigationGroupSlot* Member(const NavigationGroup* group,unsigned index) {
    if (!group || index>=group->mState.mSlots.size()) return nullptr;
    return &group->mState.mSlots[index];
}
float SpeedMultiplier(const NavigationGroupSlot* slot) {                       // 0xb379b0
    return slot ? slot->mUnknown2C:1.f;
}

void DrawAgent(Draw& out,const NavigationAgent& a,const NavigationRoute* route) {
    const auto& s=a.mSteering;
    auto group=a.mGroup.lock();
    auto* slot=Member(group.get(),s.mGroupIndex);
    double dot=double(a.mFacingZ)*a.mDirection.z+double(a.mFacingX)*a.mDirection.x;
    Text label;
    label.Format("agent: id[%d] pos[%d,%d] faceDP[%.2f] speed[%.2f - %.2f] speedMult[%.2f]",
                 int(a.mAgentId),a.mCell.x,a.mCell.z,dot,s.mSpeed,s.mSpeed/s.mMaxSpeed,SpeedMultiplier(slot));
    if (!Sentinel(a.mGoalCell))
        label.AppendFormat(" goal[%d,%d](%.2f) dist[%.2f]",a.mGoalCell.x,a.mGoalCell.z,
                           a.mUnknown6C,draw::Sqrt(s.mDistanceSquared));
    label.Append(a.mFlags&1 ? "  speeding through":"  not speeding through");
    if (group) {
        label.AppendFormat(a.mMotionFlags&1 ? "  *ignoring* group[%d]":"  group[%d]",int(group->mState.mId));
        if (!Sentinel(a.mGoalCell)) {
            auto v=s.mGoal;
            if (slot && !(a.mMotionFlags&1) && (slot->mFlags35&1))
                v=group->mPlacementFlags&1 ? slot->mGoal:slot->mPrevious;
            auto goal=TruncatedCell({v.x,0,v.z});
            label.AppendFormat(" slotGoal[%d,%d]",goal.x,goal.z);
        }
        if (auto path=group->mState.mRoute.lock())                            // 0x72cd60
            label.AppendFormat(" g_path[%d] at_goal[%d]",RouteId(*path),int(group->mPlacementFlags&1));
        else label.Append(" no g_path!");
        label.Append(group->mLeader ? " has leader ":" no leader ");
    }
    if (a.mBucketId==0xffff) label.Append(" *not active*");
    auto type=route ? route->State().mType:EPathMoveType(a.mTag);
    label.AppendFormat(" moveType[ %s ]",PathMoveTypeName(type));
    draw::AddScreenText(out,{50,70},label.Text(),10,0xffffff00);
    if (route) {
        const auto& path=route->State();
        auto p=path.mRequested,g=path.mGoalCell;
        label.Format("using path[%d] goal[%d,%d]",RouteId(*route),p.x,p.z);
        if (p.x!=g.x || p.z!=g.z) label.AppendFormat(" <*>reqGoal[%d,%d]<*>",g.x,g.z);
        draw::AddScreenText(out,{100,80},label.Text(),10,0xffffff00);
    }
}

void DrawPathWork(Draw& out,draw::HeightField h,const NavigationRouteState& path) {
    int left=path.mRemainingTicks;
    Color color=(path.mFlags18&0x41 || left) ? (left<2 ? 0xffff0000:0xffffff00):
                (path.mDirections ? 0xff90ee90:0xffffc0cb);
    auto cell=path.mStarts.empty() ? SOCellPos{-1,-1}:path.mStarts.begin()->second.mCell;
    auto start=h.Point(cell.x,cell.z);
    start.y+=.1f;
    auto p=path.mGoal;
    Vec goal{p.x,float(h.Sample(p.x,p.z)+.1f),p.z};
    auto labelPos=(goal-start)*.25f+start;
    out.Line(labelPos,goal,color);
    auto label=Text::Formatted("[%d]type[%d]:left[%d]sq[%d]",int(path.mSolverId),
                               int(std::uint8_t(path.mType)),left,path.mEstimate);
    out.labels.push_back({labelPos,label.Text(),10,color});
    for (const auto& entry:path.mStarts) {
        auto& source=entry.second;
        auto point=h.Point(source.mCell.x,source.mCell.z);
        point.y+=.5f;
        out.Line(point,labelPos,color);
        auto value=std::int16_t(source.mCost);
        label.Format("[%d]",value);
        out.labels.push_back({point,label.Text(),10,value<0 ? 0xffa52a2a:0xfffafad2});
    }
}

void DrawGroup(Draw& out,const STIMap& map,const NavigationGroup& group,Color& color) {
    const auto& s=group.mState;
    auto cell=group.mLeaderCell;
    if (Sentinel(cell)) {
        cell=s.mPreviousCell;
        if (Sentinel(cell)) return;
        // Once the fallback cell is used, subsequent groups inherit red.
        color=0xffff0000;
    }
    auto h=map.Heights().View();
    float y=std::max(h.Point(cell.x,cell.z).y,map.WaterElevation());
    Vec center{group.mLeaderPosition.x,y,group.mLeaderPosition.z};
    constexpr Vec up{0,1,0};
    out.Circle(center,up,.7f,color,8);
    out.labels.push_back({center,Text::Formatted("%d",int(s.mId)).Text(),10,color});
    out.Circle(center,up,group.mUnknown58,0xff808080,16);
    Vec heading{float(draw::Sine(s.mHeading))*3.f,0,float(draw::Cosine(s.mHeading))*3.f};
    out.Line(center,center+heading,0xffffffff);
    Vec forward{group.mForwardPoint.x,y,group.mForwardPoint.z};
    out.Circle(forward,up,.7f,0xff808080,8);
    if (!Sentinel(s.mGoalCell)) out.Line(center,h.Point(s.mGoalCell.x,s.mGoalCell.z),0xffffffff);
    out.Line(forward,forward+heading,0xff808080);
    if (group.mLeader) {
        const auto& p=group.mLeader->mPosition;
        out.Line(center,{p.x,y+.1f,p.z},0xffff00ff);
    }
    if (!s.mUnknown76) return;
    for (unsigned id:s.mOrder) {
        auto& slot=s.mSlots[id];
        Color c=!(slot.mFlags35&1) ? 0xffff0000:slot.mUnknown14.x>0 ? 0xff00ffff:0xffadd8e6;
        out.Circle({slot.mGoal.x,y,slot.mGoal.z},up,.7f,c,4);
        const auto& from=slot.mAgent->mPosition;
        out.Line({from.x,y,from.z},{slot.mPrevious.x,y,slot.mPrevious.z},c);
    }
}
} // namespace

void RDebugGpNav::Draw(Sim& sim) {
    auto& out=sim.PendingDraw();
    auto* manager=dynamic_cast<NavigationManager*>(sim.mGroupPlanner);
    if (!manager || !sim.mMap) return;
    SIM_RegisterVariables();
    auto enabled=[&](const char* name) {
        return static_cast<TSimConVar<bool>*>(CSimConCommand::Find(name))->Get(sim);
    };
    const auto& map=*sim.mMap;
    auto h=map.Heights().View();
    const auto& selection=NavigationDebugCommands::Get();
    auto* agent=selection.manager==manager ? manager->Agent(selection.debugAgent):nullptr;
    if (agent) {
        auto route=agent->FirstRoute();
        DrawAgent(out,*agent,route.get());
        if (auto* camera=sim.DebugCamera()) {
            DebugNavField field{map.Heights(),*camera,out};
            bool debugPaths=enabled("gpnav_DebugPaths");
            if (route && (enabled("gpnav_ShowFlowField") || debugPaths)) {
                auto p=agent->mPosition;
                auto y=h.Point(Trunc(p.x),Trunc(p.z)).y;
                field.Flow(&route->State(),std::max(y,map.WaterElevation()),debugPaths);
            }
            if (enabled("gpnav_ShowCostField"))
                if (auto* costs=AgentCosts(*agent)) field.Costs(*costs);
        }
    }
    if (enabled("gpnav_ShowPathWork")) {
        auto* service=sim.mPathGrids ? sim.mPathGrids->service:nullptr;
        auto& paths=service ? *service:manager->Paths();
        for (unsigned id:paths.Order()) DrawPathWork(out,h,paths.Route(id)->State());
    }
    auto pos=SimConsoleCommands::Get().context.cursor;
    auto text=Text::Formatted("[%.0f, %.0f, %.0f]",pos.x,pos.y,pos.z);
    draw::AddScreenText(out,{600,15},text.Text(),12,0xff00ffff);
    if (enabled("gpnav_ShowGroups")) {
        Color color=0xffff69b4;
        for (unsigned id:manager->GroupOrder()) DrawGroup(out,map,*manager->mGroups[id],color);
    }
    if (agent && enabled("gpnav_ShowHGrid")) {
        auto* index=dynamic_cast<NavigationIndex*>(agent->mIndex);
        if (index) {
            constexpr Color colors[]{0xffffffff,0xffa52a2a,0xffffebcd,0xffadd8e6,0xff6495ed};
            auto p=agent->mPosition;
            float y=h.Point(Trunc(p.x),Trunc(p.z)).y;
            for (unsigned level=0;level<NavigationIndex::Levels;++level) {
                if (!index->Count(level)) continue;
                ++index->mEpoch;
                float size=float(1u<<level);
                int n=int(1024.f/size);
                Color color=colors[level%5];
                out.Grid({0,y,0},{1,0,0},{0,0,1},{size,size},{n,n},color);
                for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
                    auto bucket=NavigationIndex::Bucket(i,j,level);
                    if (index->mSeen[bucket]==index->mEpoch) continue;
                    index->mSeen[bucket]=index->mEpoch;
                    auto& head=index->mHeads[bucket];
                    Vec cell{float(i)*size+size*.5f,y,float(j)*size+size*.5f};
                    for (auto* link=head.mNext;link!=&head;link=link->mNext) {
                        auto point=static_cast<NavigationLink*>(link)->agent->mPosition;
                        point.y=h.Point(Trunc(point.x),Trunc(point.z)).y;
                        out.Line(point,cell,color);
                    }
                }
            }
        }
    }
    if (agent)
        if (auto* unit=sim.mDebugUnit.Get()) PrintDebugCommandQueue(*unit);
}

void RegisterGpNavOverlay() {
    RegisterDebugOverlay<RDebugGpNav>("RDebugGpNav",".?AVRDebugGpNav@Moho@@",
                                      "GpNav","Display gpnav debug information");
}
} // namespace Moho
