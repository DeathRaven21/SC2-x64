#include "CommandActionReflect.h"
#include "AniManipulatorFields.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "CommandCarrierLand.h"
#include "CommandCarrierLaunch.h"
#include "CommandCarrierRetrieve.h"
#include "CoordsReflect.h"
#include "Unit.h"

namespace Moho {
namespace {
using namespace gpg;
using ani_fields::Field;
using ani_fields::Value;

template<class Task> void Describe(BlueprintType<Task>& type) {
    type.Defaults();
    type.template Base<CCommandTask>();
}

template<class Archive> void Retrieve(Archive* a,void* p,int,RRef*) {           // 0x6d3340, 0x6d33d0
    auto& t=*static_cast<CUnitCarrierRetrieve*>(p);
    Field<CCommandTask>(*a,t);
    Value(*a,t.mComplete);
    Field(*a,t.mRemaining);
}
template<class Archive> void Land(Archive* a,void* p,int,RRef*) {               // 0x6d3460, 0x6d35a0
    auto& t=*static_cast<CUnitCarrierLand*>(p);
    Field<CCommandTask>(*a,t);
    Field<WeakPtr<Unit>>(*a,t.mCarrier);
    Value(*a,t.mBoarded);
    Value(*a,t.mDelay);
    Value(*a,t.mHeight);
    Field(*a,t.mPoint);
    Field(*a,t.mDirection);
    Field(*a,t.mApproach);
}
template<class Archive> void Launch(Archive* a,void* p,int,RRef*) {             // 0x6d3700, 0x6d37c0
    auto& t=*static_cast<CUnitCarrierLaunch*>(p);
    Field<CCommandTask>(*a,t);
    Field(*a,t.mGoal);
    Value(*a,t.mSelected);
    Field(*a,t.mRemaining);
}
} // namespace

void COMMAND_RegisterCarrierTasks() {
    COMMAND_RegisterBuildTasks();
    ENTITYSET_RegisterReflection();
    COORDS_RegisterReflection();
    static BlueprintType<CUnitCarrierRetrieve> retrieve("CUnitCarrierRetrieve",
                                                        ".?AVCUnitCarrierRetrieve@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitCarrierRetrieve> retrieveFields(Retrieve<ReadArchive>,Retrieve<WriteArchive>);
    static BlueprintType<CUnitCarrierLand> land("CUnitCarrierLand",".?AVCUnitCarrierLand@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitCarrierLand> landFields(Land<ReadArchive>,Land<WriteArchive>);
    static BlueprintType<CUnitCarrierLaunch> launch("CUnitCarrierLaunch",".?AVCUnitCarrierLaunch@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitCarrierLaunch> launchFields(Launch<ReadArchive>,Launch<WriteArchive>);
}
} // namespace Moho
