#include "UnitLifecycle.h"
#include "EconomyEvent.h"
#include "EntityIntel.h"
#include "CommandInteract.h"
#include "AiAttacker.h"
#include "AiBuilder.h"
#include "AiNavigator.h"
#include "AiTransport.h"
#include "CommandCosts.h"
#include "CommandDispatch.h"
#include "CommandQueue.h"
#include "NavigationManager.h"
#include "SimBeat.h"
#include "Unit.h"
#include "UnitAnimation.h"
#include "UnitMotion.h"
#include "UnitBlueprint.h"

namespace Moho {
UnitLifecycle::UnitLifecycle()=default;
UnitLifecycle::~UnitLifecycle()=default;

UnitLifecycle& Unit::EnsureLifecycle() {
    if (!mLifecycle) mLifecycle=std::make_shared<UnitLifecycle>();
    return *mLifecycle;
}

namespace {
// A live simulation supplies owned components. Scriptless units can borrow
// components from a host. Either way the field goes null before destruction.
template<class T>
void Release(T*& slot,UnitLifecycle* state,std::unique_ptr<T> UnitLifecycle::*owner) {
    slot=nullptr;
    if (state) (state->*owner).reset();
}
} // namespace

void Unit::ReleaseCommandHandlers() {
    auto state=mLifecycle;
    if (mCommandQueue) mCommandQueue->Clear();
    if (mAlternateQueue) mAlternateQueue->Clear();
    if (mDispatchIL) mDispatchIL->DetachAll();
    Release(mDispatchIL,state.get(),&UnitLifecycle::mDispatchIL);
    if (mCommandIL) mCommandIL->mCommands.clear();
    Release(mDispatch,state.get(),&UnitLifecycle::mDispatch);
    Release(mAlternateDispatch,state.get(),&UnitLifecycle::mAlternateDispatch);
}

void Unit::CleanupAfterDeath() {
    mUnknown9B1=false;
    auto state=mLifecycle;
    if (mAttacker) mAttacker->OnDestroy();
    ReleaseCommandHandlers();
    UnitLifecycle::ReleaseComponents(*this,state.get(),false);

    if (mNavigationAgent && GetUnitBlueprint() && GetUnitBlueprint()->mNavigation.mDisableOnKilled) {
        if (auto* manager=dynamic_cast<NavigationManager*>(mSim?mSim->mGroupPlanner:nullptr))
            manager->RemoveAgent(mNavigationAgent);
        mNavigationAgent=nullptr;
    }
}

void UnitLifecycle::ReleaseComponents(Unit& unit,UnitLifecycle* state,bool final) {
    Release(unit.mAttacker,state,&UnitLifecycle::mAttacker);
    if (final && state && state->mTransport) state->mTransport->DetachAll(true);
    Release(unit.mTransport,state,&UnitLifecycle::mTransport);
    Release(unit.mNavigator,state,&UnitLifecycle::mNavigator);
    if (final) Release(unit.mUnitMotion,state,&UnitLifecycle::mUnitMotion);
    Release(unit.mBuilder,state,&UnitLifecycle::mBuilder);
    Release(unit.mSiloBuild,state,&UnitLifecycle::mSiloBuild);
    Release(unit.mCommandQueue,state,&UnitLifecycle::mCommandQueue);
    Release(unit.mAlternateQueue,state,&UnitLifecycle::mAlternateQueue);
    Release(unit.mCommandIL,state,&UnitLifecycle::mCommandIL);
}

void SimBeatServices::CleanupUnit(Unit& unit) { unit.CleanupAfterDeath(); }
} // namespace Moho
