#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishItem.h"
#include "AiSkirmishStrategicManager.h"
#include "AiMarker.h"
#include "CAiBrain.h"
#include "GameSort.h"
#include "LuaFactory.h"
#include "Sim.h"
#include "gpg/Log.h"
#include <algorithm>

namespace Moho {
LuaMetatableFactory& SkirmishBaseMethods() {                                  // 0x925190
    static LuaMetatableFactory factory{LuaSaveSlot::SkirmishBase};
    return factory;
}

void AiSkirmishManager::Start(CAiBrain& brain,const std::string& name) {
    auto* stage=brain.mTaskStages[4];
    if (mThread || !stage) throw std::logic_error("invalid skirmish manager task stage");
    mBrain=&brain;
    stage->NewThread(this,false);
    mBaseName=name;
}

int AiSkirmishManager::Execute() {
    if (mItems.empty()) {
        OnSweep();
        return int(mPeriod);
    }
    if (!mNext && mSort) {
        GameSort(mItems.begin(),mItems.end(),int(mItems.size()),[](auto* a,auto* b) {
            return a->mPriority>b->mPriority;
        });
        mSort=false;
    }
    if (!mPeriod) throw std::logic_error("invalid skirmish manager period");
    auto count=std::max<std::size_t>(1,mItems.size()/mPeriod);
    while (count--) {
        if (mNext>=mItems.size()) {
            mNext=0;
            OnSweep();
            break;
        }
        ++mNext;
    }
    return 1;
}

void AiFormSkirmishManager::OnSweep() {
    for (std::size_t i=0;i<mItems.size();++i) {
        if (!mItems[i]->ConditionsMet(nullptr)) continue;
        if (!mBrain) throw std::logic_error("missing skirmish formation brain");
        mItems[i]->Form(*mBrain);
    }
}

AiSkirmishBase::AiSkirmishBase(CAiBrain& brain,const std::string& name,gpg::Vector3 position,float radius)
    : CScriptObject(SkirmishBaseMethods().Get(brain.mSim->mLua)),mPosition(position),
      mState(std::make_shared<AiSkirmishBaseState>()) {
    auto& s=*mState;
    auto& sim=*brain.mSim;
    s.mBrain=&brain;
    s.mName=name;
    s.mActive=true;
    s.mMassTarget=.5f;
    s.mEngineerLimit=2;
    s.mRadius=radius;
    s.mNeedEngineer=true;
    s.mFactories->Start(brain,name);
    s.mEngineers->Start(brain,name);
    s.mFormations->Start(brain,name);
    s.mBudget=std::make_unique<AiSkirmishResourceManager>(sim);
    mResources=s.mBudget.get();
    auto naval=sim.mGraphs->Nearest(MARKERTYPE_NavalArea,mPosition);
    float dx=naval.x-mPosition.x,dz=naval.z-mPosition.z;
    s.mNaval=dx*dx+dz*dz<radius*radius*2.f;
    ScanMassPoints();
    RefreshMassPoints();
}

AiSkirmishBase* AiSkirmishStrategicManager::AddBase(const std::string& name,gpg::Vector3 position,float radius) {
    if (mBases.count(name)) {
        gpg::LOG_Printf("AiBrain: Could not add new base - Already have base named %s",name.c_str());
        return nullptr;
    }
    if (!mBrain || !mBrain->mSim || !mBrain->mSim->mLua || !mBrain->mSim->mGraphs)
        throw std::logic_error("missing simulation context for skirmish base");
    auto base=std::make_unique<AiSkirmishBase>(*mBrain,name,position,radius);
    auto* p=base.get();
    mOwnedBases.push_back(std::move(base));
    mBases.emplace(name,p);
    return p;
}
} // namespace Moho
