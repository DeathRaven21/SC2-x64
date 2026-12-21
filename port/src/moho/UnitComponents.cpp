#include "UnitComponents.h"
#include "AiAttackerImpl.h"
#include "AiBuilder.h"
#include "AiNavigator.h"
#include "AiSiloBuild.h"
#include "AiTransport.h"
#include "CommandBuild.h"
#include "CommandList.h"
#include "CommandQueue.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitLifecycle.h"
#include "UnitMotion.h"
#include "WeaponBlueprint.h"

namespace Moho {
namespace {
template<class T>
void Install(Unit& unit,T*& view,std::unique_ptr<T> UnitLifecycle::*slot,std::unique_ptr<T> next) {
    auto& owner=unit.EnsureLifecycle().*slot;
    // The old component can query its unit during teardown.
    view=next.get();
    owner=std::move(next);
}
} // namespace

void InstallUnitMotion(Unit& u,ERuleBPUnitMovementType type) {
    if (type<RULEUMT_Land || type>RULEUMT_AmphibiousFloating) return;
    Install(u,u.mUnitMotion,&UnitLifecycle::mUnitMotion,CUnitMotion::Create(u));
    Install(u,u.mNavigator,&UnitLifecycle::mNavigator,
            type==RULEUMT_Air?CreateAiNavigatorAir(u):CreateAiNavigatorLand(u));
}

void InstallUnitQueues(Unit& u) {
    Install(u,u.mCommandQueue,&UnitLifecycle::mCommandQueue,std::make_unique<CUnitCommandQueue>(&u));
    Install(u,u.mAlternateQueue,&UnitLifecycle::mAlternateQueue,std::make_unique<CUnitCommandQueue>(&u));
    Install(u,u.mCommandIL,&UnitLifecycle::mCommandIL,std::make_unique<CUnitCommandIL>(&u));
}

void InstallUnitDispatchers(Unit& u) {
    Install(u,u.mDispatch,&UnitLifecycle::mDispatch,CreateCommandDispatch(u));
    Install(u,u.mAlternateDispatch,&UnitLifecycle::mAlternateDispatch,CreateCommandDispatch(u,u.mAlternateQueue));
    Install(u,u.mDispatchIL,&UnitLifecycle::mDispatchIL,CreateCommandILDispatch(u));
}

void InstallUnitTransport(Unit& u) {
    Install(u,u.mTransport,&UnitLifecycle::mTransport,CreateAiTransport(u));
}

void InstallUnitSilo(Unit& u) {
    Install(u,u.mSiloBuild,&UnitLifecycle::mSiloBuild,CreateAiSiloBuild(u));
}

void InstallUnitBuilder(Unit& u) {
    Install(u,u.mBuilder,&UnitLifecycle::mBuilder,CreateAiBuilder(u));
}

void InstallUnitWeapons(Unit& u,bool restoring) {
    const auto& weapons=u.GetUnitBlueprint()->mResolvedWeapons;
    // 0x79b380 creates the attacker for any nonempty list. At 0x796678
    // initial creation waits until it encounters a non-dummy weapon.
    auto count=weapons.size();
    if (restoring && count)
        Install(u,u.mAttacker,&UnitLifecycle::mAttacker,CreateAiAttacker(u));
    for (std::size_t i=0;i<count && i<weapons.size();++i) {
        auto* bp=weapons[i];
        if (!bp || bp->mDummyWeapon) continue;
        if (!u.mAttacker) {
            Install(u,u.mAttacker,&UnitLifecycle::mAttacker,CreateAiAttacker(u));
            u.mUnitConstant.mUnknown00=true;
        }
        u.mAttacker->AddWeapon(*bp);
    }
}
} // namespace Moho
