#include "SimArmy.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "PlatoonTask.h"
#include "PlatoonTeleport.h"
#include "Sim.h"

namespace Moho {
CPlatoon* SimArmy::FindMergePlatoon(const gpg::Vector3& pos,float radius,const CPlatoon& source,
                                    ESkirmishPlatoonTaskType type) const {
    auto* brain=GetBrain();
    auto* manager=brain?brain->GetStrategicManager():nullptr;
    if (!manager || manager->mDifficulty<2) return nullptr;
    for (auto* p:mPlatoons) {
        if (!p || !p->mFlag12F || p==&source || !p->mController || p->mController->mType!=type)
            continue;
        auto center=PlatoonPosition(*p);
        float x=pos.x-center.x,z=pos.z-center.z;
        if (z*z+x*x<=radius*radius) return p;
    }
    return nullptr;
}

CPlatoon* AiSkirmishTeamManager::FindMergePlatoon(SimArmy& owner,const gpg::Vector3& pos,
        float radius,const CPlatoon& source,ESkirmishPlatoonTaskType type) const {
    auto* sim=owner.GetSim();
    if (!sim) return nullptr;
    for (auto index:mArmies) {
        auto* army=index<sim->mArmies.size()?sim->mArmies[index]:nullptr;
        if (!army || army->mVariable.mUnknown160) continue;
        // The owner may draw from itself even when it is the leader.
        if (army->mConstant.mIndex==mLeader && army!=&owner) continue;
        if (auto* found=army->FindMergePlatoon(pos,radius,source,type)) return found;
    }
    return nullptr;
}
} // namespace Moho
