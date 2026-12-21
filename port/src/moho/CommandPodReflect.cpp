#include "CommandPod.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "RWeakPtrType.h"
#include "Unit.h"
#include "gpg/Archive.h"

namespace Moho {
namespace {
using namespace gpg;

template<class Task> void Describe(BlueprintType<Task>& t) {                 // 0x6ef650, 0x6f06a0
    t.Defaults();
    t.template Base<CCommandTask>();
}
template<class Task> void Load(ReadArchive* a,void* p,int,RRef*) {             // 0x6f16d0, 0x6f1820
    auto& t=*static_cast<Task*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&t),&owner);
    ReadCommandTaskPointer(*a,t.mParent,&owner);
    a->Read(RTYPE_Of<WeakPtr<Unit>>(),static_cast<WeakPtr<Unit>*>(&t.mPlatform),&owner);
}
template<class Task> void Save(WriteArchive* a,void* p,int,RRef*) {            // 0x6f1770, 0x6f18c0
    auto& t=*static_cast<Task*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&t),&owner);
    WriteCommandTaskPointer(*a,t.mParent,&owner);
    a->Write(RTYPE_Of<WeakPtr<Unit>>(),static_cast<WeakPtr<Unit>*>(&t.mPlatform),&owner);
}
} // namespace

void COMMAND_RegisterPodTasks() {
    COMMAND_RegisterBuildTasks();
    static BlueprintType<CUnitPodAssist> assist("CUnitPodAssist",".?AVCUnitPodAssist@Moho@@",Describe<CUnitPodAssist>);
    static BlueprintType<CUnitPodDock> dock("CUnitPodDock",".?AVCUnitPodDock@Moho@@",Describe<CUnitPodDock>);
    static SerSaveLoadHelper<CUnitPodAssist> assistFields(Load<CUnitPodAssist>,Save<CUnitPodAssist>);
    static SerSaveLoadHelper<CUnitPodDock> dockFields(Load<CUnitPodDock>,Save<CUnitPodDock>);
}
} // namespace Moho
