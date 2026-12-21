#include "CommandCostume.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "CommandTaskActions.h"
#include "GameRules.h"
#include "RWeakPtrType.h"
#include "SerializedEnum.h"
#include "Unit.h"
#include "UnitAnimation.h"
#include "gpg/RVectorType.h"

namespace Moho {
CUnitCostumeTask::CUnitCostumeTask(Unit* target,const Names* names,EUnitCostumeLayer layer,
                                   bool clear,bool refresh)
    : mTarget(target),mLayer(layer),mClear(clear),mRefresh(refresh) {
    if (names && !names->empty()) mSets=*names;
}

CUnitCostumeTask* CreateCostumeTask(Unit* target,const CUnitCostumeTask::Names* names,
                                     EUnitCostumeLayer layer,bool clear,bool refresh) {
    return new CUnitCostumeTask(target,names,layer,clear,refresh);
}

int CUnitCostumeTask::Execute() {
    auto* costumes=mTarget?mTarget->mCostumes:nullptr;
    if (!costumes) return -1;
    if (mClear) costumes->Clear(mLayer);
    auto* rules=mTarget->mSim->mRules;
    for (auto& id:mSets)
        if (auto* set=rules->FindCostumeSet(RResId(id.c_str()))) costumes->Add(*set,mLayer);
    if (mRefresh) {
        if (auto* actions=mTarget->mSim->mCommandActions) {
            actions->RefreshCostume(*mTarget);
            if (auto* anim=mTarget->mUnitAnimation)
                actions->CostumeAnimation(*anim,"CostumeChange",-1,nullptr,-1);
        } else {
            RefreshUnitCostume(*mTarget);
            if (auto* anim=mTarget->mUnitAnimation) anim->Dispatch("CostumeChange");
        }
    }
    return -1;
}

namespace {
using namespace gpg;
using Task=CUnitCostumeTask;
void Load(ReadArchive* a,void* object,int,RRef*) {                            // 0x6daa10
    auto& t=*static_cast<Task*>(object);
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&t),&owner);
    t.mTarget=RWeakPtrType<Unit>::ReadTarget(a,&owner);
    a->Read(RTYPE_Of<Task::Names>(),&t.mSets,&owner);
    a->Read(RTYPE_Of<EUnitCostumeLayer>(),&t.mLayer,&owner);
    a->ReadBool(&t.mClear);
    a->ReadBool(&t.mRefresh);
}
void Save(WriteArchive* a,void* object,int,RRef*) {                           // 0x6daaf0
    auto& t=*static_cast<Task*>(object);
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&t),&owner);
    RWeakPtrType<Unit>::WriteTarget(a,t.mTarget,&owner);
    a->Write(RTYPE_Of<Task::Names>(),&t.mSets,&owner);
    a->Write(RTYPE_Of<EUnitCostumeLayer>(),&t.mLayer,&owner);
    a->WriteBool(t.mClear);
    a->WriteBool(t.mRefresh);
}
} // namespace

void COMMAND_RegisterCostumeTask() {
    COMMAND_RegisterBuildTasks();
    gpg::RTYPE_RegisterStringVector();
    // 0x107a100 registers the enum without serializer callbacks. Preserve
    // the archive's reset path on this field, including the following bools.
    static constexpr gpg::REnumValue layers[]={{UCL_Default,"UCL_Default"},{UCL_Dynamic,"UCL_Dynamic"}};
    static detail::SerializedEnumInfo layer(typeid(EUnitCostumeLayer),"EUnitCostumeLayer",
                                          ".?AW4EUnitCostumeLayer@Moho@@","UCL_",layers,2);
    static BlueprintType<Task> type("CUnitCostumeTask",".?AVCUnitCostumeTask@Moho@@",
        [](auto& t) { t.Defaults(); t.template Base<CCommandTask>(); });
    static SerSaveLoadHelper<Task> fields(Load,Save);
}
} // namespace Moho
