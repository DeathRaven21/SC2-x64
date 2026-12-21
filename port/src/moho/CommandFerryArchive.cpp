#include "CommandActionReflect.h"
#include "AniManipulatorFields.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "CommandFerry.h"
#include "CommandWaitForFerry.h"
#include "CoordsReflect.h"
#include "Unit.h"
#include <type_traits>

namespace Moho {
namespace {
using namespace gpg;
using ani_fields::Field;
using ani_fields::Value;

template<class T> void Describe(BlueprintType<T>& type) {
    type.Defaults();
    type.template Base<CCommandTask>();
}

template<class Archive,class Task> void Transfer(Archive* a,void* p,int,RRef*) {
    auto& t=*static_cast<Task*>(p);
    RRef owner{};
    Field<CCommandTask>(*a,t);
    if constexpr (std::is_same_v<Archive,ReadArchive>)
        ReadCommandTaskPointer(*a,t.mParent,&owner);
    else
        WriteCommandTaskPointer(*a,t.mParent,&owner);
    if constexpr (std::is_same_v<Task,CUnitFerryTask>) {                       // 0x6dfbc0, 0x6dfd00
        Value(*a,t.mIndex);
        Value(*a,t.mFollowing);
        Field(*a,t.mStart);
        Field<WeakPtr<Unit>>(*a,t.mGuarded);
        Field<WeakPtr<Unit>>(*a,t.mFactory);
        Field<WeakPtr<Unit>>(*a,t.mBeacon);
    } else {                                                                  // 0x6dfe70, 0x6dff40
        Field<WeakPtr<Unit>>(*a,t.mBeacon);
        Field(*a,t.mGoal);
    }
}

template<class T> void Register(const char* name,const char* rtti) {
    static BlueprintType<T> type(name,rtti,Describe);
    static SerSaveLoadHelper<T> helper(Transfer<ReadArchive,T>,Transfer<WriteArchive,T>);
}
} // namespace

void COMMAND_RegisterFerryTasks() {
    COMMAND_RegisterBuildTasks();
    COORDS_RegisterReflection();
    TRANSFORM_RegisterReflection();
    Register<CUnitFerryTask>("CUnitFerryTask",".?AVCUnitFerryTask@Moho@@");
    Register<CUnitWaitForFerryTask>("CUnitWaitForFerryTask",".?AVCUnitWaitForFerryTask@Moho@@");
}
} // namespace Moho
