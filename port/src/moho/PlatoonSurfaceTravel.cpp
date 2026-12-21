#include "PlatoonSurfaceTravel.h"
#include "CommandPath.h"
#include "EntityScript.h"
#include "InfluenceMap.h"
#include "LuaVectors.h"
#include "Platoon.h"
#include "PlatoonTeleport.h"
#include "PlatoonTransport.h"
#include "PlatoonTransportTask.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"

namespace Moho {
namespace {
const gpg::Vector3* Landing(const CPlatoon& platoon,const std::vector<gpg::Vector3>& route,
                            EThreatType kind) {
    auto* map=platoon.mArmy->GetInfluenceMap();
    if (!map) return nullptr;
    for (auto it=route.rbegin();it!=route.rend();++it) {
        if (map->ThreatAt(*it,1,false,kind,ALLIANCE_Enemy)>=20) continue;
        if (PathAllowed(*platoon.mSim,int(it->x),int(it->z),PlatoonPathMove(platoon),0xfe)) return &*it;
    }
    return nullptr;
}

float HorizontalSq(const gpg::Vector3& a,const gpg::Vector3& b) {
    float dx=a.x-b.x,dz=a.z-b.z;
    return dx*dx+dz*dz;
}
} // namespace

bool TryPlatoonGate(PlatoonTask& parent,const std::vector<gpg::Vector3>& route) {
    auto& p=*parent.mPlatoon;
    auto* landing=Landing(p,route,THREATTYPE_Land);
    // x86 reads a stack temporary even if no waypoint qualified.
    if (!landing || HorizontalSq(PlatoonPosition(p),*landing)<10000.f) return false;
    auto* gate=FindPlatoonTeleporter(p,*landing);
    if (!gate || !(HorizontalSq(gate->GetPosition(),PlatoonPosition(p))<15625.f)) return false;
    new PlatoonUseTeleportTask(parent,*landing,SQUADCLASS_Attack);
    return true;
}

bool TryPlatoonLift(PlatoonTask& parent,const std::vector<gpg::Vector3>& route) {
    auto& p=*parent.mPlatoon;
    auto* landing=Landing(p,route,THREATTYPE_AntiAir);
    if (!landing) return false;
    new PlatoonTransportTask(parent,*landing,PlatoonPosition(p));
    return true;
}

void DrawPlatoonCircle(CPlatoon& platoon,const gpg::Vector3& center,float radius) {
    auto* state=platoon.mSim->mLua;
    if (!state) return;
    CallEntityMethod(platoon,"DrawDebugCircle",SCR_VectorObject(state,center),radius);
}
} // namespace Moho
