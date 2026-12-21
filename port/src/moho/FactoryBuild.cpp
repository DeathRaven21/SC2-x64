#include "FactoryBuild.h"
#include "AiBuilder.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "CommandUpgrade.h"
#include "IssueCommand.h"
#include "NavigationAgent.h"
#include "Sim.h"
#include "SimSpawn.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
CFactoryBuildTask::CFactoryBuildTask(CCommandTask& parent,RUnitBlueprint& type,
                                     CUnitCommand* command,Unit* assist)
    :CCommandTask(parent),mParent(&parent),mBlueprint(&type),
     mBuild(*parent.mUnit,"FactoryBuild"),mAssistFactory(assist),
     mHadCommand(command!=nullptr),mCommand(command) {}

CFactoryBuildTask::~CFactoryBuildTask() {
    if (!mUnit) return;
    auto& u=mUnit->mUnitVariable;
    u.mUnknown20&=~((1ll<<UNITSTATE_Busy)|(1ll<<UNITSTATE_Building));
    u.mUnknown2C[3]=0;
    bool success=mUnknown24==4;
    mBuild.Stop(success);
    if (mResultOut) *mResultOut=success?AIRESULT_Success:AIRESULT_Fail;
}

void CFactoryBuildTask::Forward(Unit& built,bool afterTransport) {
    if (!mUnit->mBuilder || mUnit->HasUnitMotion()) return;
    auto commands=mUnit->mBuilder->Commands();
    // 0x6c59b0 replaces the entire list, including an empty assist rally.
    if (auto* other=mAssistFactory.Get(); other && other->mBuilder)
        commands=other->mBuilder->Commands();
    for (auto& link:commands) {
        auto* cmd=link.Get();
        if (!cmd) continue;
        auto type=cmd->mVariable.mType;
        if (type==UNITCOMMAND_TransportLoadUnits &&
            (built.HasCategory("AIR") || built.HasCategory("NAVAL"))) continue;
        if (type!=UNITCOMMAND_Move) afterTransport=false;
        if (afterTransport) continue;
        if (!built.mCommandQueue) throw std::logic_error("factory output requires a command queue");
        built.mCommandQueue->Append(*cmd);
    }
}

namespace {
Unit& GuardRoot(Unit& factory) {
    auto* root=&factory;
    std::vector<Unit*> seen;
    while (auto* next=root->GuardTarget()) {
        if (next==&factory || std::find(seen.begin(),seen.end(),next)!=seen.end()) break;
        seen.push_back(next);
        root=next;
    }
    return *root;
}

Unit* TransportFor(Unit& factory) {
    auto guards=factory.mGuards.mMembers;
    Unit* choice=nullptr;
    for (auto* e:guards) {
        auto* u=e?e->AsUnit():nullptr;
        if (!u || !u->HasCategory("TRANSPORTATION") || !u->HasState(UNITSTATE_Ferrying)) continue;
        if (!choice || !u->HasState(UNITSTATE_Moving)) choice=u;
        if (!choice->HasState(UNITSTATE_Moving)) break;
    }
    return choice;
}
} // namespace

int CFactoryBuildTask::Execute() {
    if (mHadCommand && !mCommand.Get()) return -1;
    auto& u=mUnit->mUnitVariable;
    switch (mUnknown24) {
    case 0: {
        if (!mUnit->CanBuild(*mBlueprint)) return -1;
        if (u.mFlags68[3] || u.mFlags68[5]) return 10;
        auto& attach=mUnit->GetUnitBlueprint()->mDisplay.mBuildAttachBone;
        int bone=attach.empty()?0:mUnit->FindBone(attach.c_str());
        auto position=mUnit->WorldPose(bone).position;
        if (!mSim->mSpawn) throw std::logic_error("factory build requires a spawn service");
        SUnitCreationData data(*mUnit->mArmy,*mBlueprint,position,mUnit->mVariable.mLayer,
                               mUnit,InstantBuild(*mSim));
        auto* target=mSim->mSpawn->CreateUnit(data,true);
        if (!target) return 10;
        auto& fire=target->GetAttributes().mFireState;
        if (fire!=u.mAttributes.mFireState) {
            fire=u.mAttributes.mFireState;
            target->mVariable.mUnknown116=true;
        }
        mBuild.Start(target);
        u.mUnknown20|=1ll<<UNITSTATE_Building;
        ++mUnknown24;
        [[fallthrough]];
    }
    case 1: {
        if (!mBuild.HasLiveTarget()) {
            mBuild.Stop(false);
            mUnknown24=0;
            return 10;
        }
        if (!mBuild.Step()) return 1;
        u.mUnknown20&=~(1ll<<UNITSTATE_Building);
        if (auto* command=mCommand.Get()) command->mUnknown14B=false;
        auto& built=*mBuild.mTarget.Get();
        mBuild.Stop(true);
        ++mUnknown24;
        auto& root=GuardRoot(*mUnit);
        if (built.HasUnitMotion()) {
            auto* transport=TransportFor(root);
            if (transport) {
                CommandUnits list;
                list.Insert(&built);
                SUnitCommand load(UNITCOMMAND_TransportLoadUnits);
                // The carrier gates issuance. The target passed to 0x6574d0
                // is [esp+0x18], the root factory, even with multiple ferries.
                load.mTarget=SCommandTarget(&root).Snapshot();
                UNIT_IssueCommand(*mUnit->mSim,load,list,false,UNIT_CanIssueCommand);
            }
            Forward(built,transport!=nullptr);
            if (built.mNavigationAgent) built.mNavigationAgent->mSteering.mFlags80|=1;
        }
        return 0;
    }
    case 2:
        if (mResult==AIRESULT_Fail) {
            mUnknown24=0;
            return 0;
        }
        u.mUnknown2C[3]=0;
        ++mUnknown24;
        return 1;
    case 3:
        if (mUnit->HasState(UNITSTATE_Busy)) return 10;
        ++mUnknown24;
        if (auto* command=mCommand.Get()) command->mUnknown14B=true;
        return -1;
    default: return -1;
    }
}

CCommandTask* CommandTaskFactory::FactoryBuild(CCommandTask& parent,RUnitBlueprint& next,
                                                CUnitCommand* cmd,Unit* assist) {
    return new CFactoryBuildTask(parent,next,cmd,assist);
}
} // namespace Moho
