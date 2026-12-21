#include "ArmyDebug.h"
#include "../gpg/FloatMath.h"
#include "CAiBrain.h"
#include "DebugDraw.h"
#include "HeightMap.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimConsole.h"
#include <stdexcept>

namespace Moho {
namespace {
template<class T> T Setting(Sim& sim,const char* name) {
    SIM_RegisterVariables();
    auto* value=dynamic_cast<TSimConVar<T>*>(CSimConCommand::Find(name));
    if (!value) throw std::logic_error(name);
    return value->Get(sim);
}
} // namespace

STreeNode::STreeNode(const STreeNode& v)
    : mName(v.mName),
      mPosition{gpg::LoadX87(v.mPosition.x),gpg::LoadX87(v.mPosition.y),gpg::LoadX87(v.mPosition.z)},
      mAdjacent(v.mAdjacent),mValue3C(gpg::LoadX87(v.mValue3C)),mPrevious(v.mPrevious),
      mValue44(gpg::LoadX87(v.mValue44)),mValue48(gpg::LoadX87(v.mValue48)),mFlag4C(v.mFlag4C) {}

draw::DebugDraw& Sim::PendingDraw() {
    if (!mPendingRequest) mPendingRequest=std::make_shared<draw::DebugDraw>();
    return *mPendingRequest;
}

void DrawPlayableArea(Sim& sim,const SimArmy& army) {
    if (!Setting<bool>(sim,"AI_RenderDebugPlayableRect") || army.mVariable.mUnknown10C ||
        sim.mFocusArmy!=army.mConstant.mIndex) return;
    auto& draw=sim.PendingDraw();
    if (!sim.mMap) throw std::logic_error("playable area requires a map");
    const auto& area=sim.mMap->PlayableArea();
    const auto heights=sim.mMap->Heights().View();
    float x0=float(area.x0),x1=float(area.x1),z0=float(area.y0),z1=float(area.y1);
    const draw::Point2 points[]{{x0,z0},{x0,z1},{x1,z1},{x1,z0}};
    for (int i=0;i<4;++i) draw.TerrainLine(points[i],points[(i+1)%4],0xff7f7f7fu,heights);
}

void DrawAttackVectors(const CAiBrain& brain) {
    auto* sim=brain.mSim;
    if (!sim || !sim->mMap) throw std::logic_error("attack vectors require a simulation map");
    auto& draw=sim->PendingDraw();
    auto terrain=sim->mMap->Heights().View();
    int w=terrain.width-1,h=terrain.height-1;
    // This build counts the horizontal lines by width, and the vertical
    // lines by height, even when the dimensions differ.
    for (int i=0;i<w/32;++i)
        draw.Line({0,0,float(i*32)},{float(w),0,float(i*32)},0xff7fff7fu);
    for (int i=0;i<h/32;++i)
        draw.Line({float(i*32),0,0},{float(i*32),0,float(h)},0xff7fff7fu);
    for (auto& v:brain.mAttackVectors) {
        draw.Circle(v.position,{0,1,0},5.f,0xffff0000u,6);
        draw.Line(v.position,v.position+v.velocity,0xffffff00u);
    }
}

void DrawPathGraph(const CAiBrain& brain) {
    if (!brain.mSim || !brain.mArmy) throw std::logic_error("path graph requires an army");
    auto& draw=brain.mSim->PendingDraw();
    auto* graphs=brain.mSim->mGraphs;
    auto* sim=brain.mArmy->GetSim();
    if (!sim) throw std::logic_error("path graph requires a simulation");
    int kind=Setting<int>(*sim,"AI_DebugPathGraphs_Type");
    const char* name="";
    unsigned color=0xffffffffu;
    switch (kind) {
    case 0: name="LandGraph";color=0xff00ff00u;break;
    case 1: name="AirGraph";color=0xffff0000u;break;
    case 2: name="AmphibiousGraph";color=0xff00ffffu;break;
    case 3: name="NavalGraph";color=0xff0000ffu;break;
    }
    if (!graphs) return;
    auto it=graphs->mTrees.find(name);
    if (it==graphs->mTrees.end()) return;
    // The original makes a copy and indexes it with operator[]. Unknown
    // edges can insert new nodes while iterating. Their x86 positions were
    // uninitialized, so inserted nodes use the origin in the native port.
    auto copy=it->second;
    for (auto& pair:copy.mNodes) {
        auto& node=pair.second;
        draw.Circle(node.mPosition,{0,1,0},5.f,color,6);
        for (auto& key:node.mAdjacent)
            draw.Line(node.mPosition,copy.mNodes[key].mPosition,color);
    }
}
} // namespace Moho
