#include "CommandGuard.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "CommandEscort.h"
#include "CommandTargetReflect.h"
#include "CoordsReflect.h"
#include "RWeakPtrType.h"
#include "Unit.h"
#include "gpg/Archive.h"
#include <cstdint>

namespace Moho {
namespace {
using namespace gpg;
template<class Task> void Describe(BlueprintType<Task>& t) {                  // 0x6dadd0, 0x6e0c10
    t.Defaults();
    t.template Base<CCommandTask>();
    Task sample;
    auto* listener=static_cast<Listener<ECommandEvent>*>(&sample);
    auto* type=RTYPE_Of<Listener<ECommandEvent>>();
    int offset=int(std::uintptr_t(listener)-std::uintptr_t(&sample));
    t.AddBase({type->GetName(),type,offset});
}

template<class T> void Field(ReadArchive& a,T& v,RRef* owner) {
    a.Read(RTYPE_Of<T>(),&v,owner);
}
template<class T> void Field(WriteArchive& a,T& v,RRef* owner) {
    a.Write(RTYPE_Of<T>(),&v,owner);
}
void Flag(ReadArchive& a,bool& v) { a.ReadBool(&v); }
void Flag(WriteArchive& a,bool& v) { a.WriteBool(v); }
void Parent(ReadArchive& a,CCommandTask*& p,RRef* r) { ReadCommandTaskPointer(a,p,r); }
void Parent(WriteArchive& a,CCommandTask* p,RRef* r) { WriteCommandTaskPointer(a,p,r); }
void Cell(ReadArchive& a,SOCellPos& p) {
    unsigned v{};
    a.ReadUInt(&v);
    p={std::int16_t(v),std::int16_t(v>>16)};
}
void Cell(WriteArchive& a,SOCellPos& p) {
    a.WriteUInt(std::uint16_t(p.x)|(unsigned(std::uint16_t(p.z))<<16));
}

// The command broadcaster owns listener links in the archive. Loading a
// task on its own restores weak references without subscribing it again.
template<class Archive,class Task> void Common(Archive& a,Task& t,RRef* r) {
    Field(a,static_cast<CCommandTask&>(t),r);
    Parent(a,t.mParent,r);
    Field(a,static_cast<WeakPtr<CUnitCommand>&>(t.mWork),r);
    Field(a,static_cast<WeakPtr<CUnitCommand>&>(t.mCommand),r);
    Field(a,static_cast<CAiTarget&>(t.mTarget),r);
    Flag(a,t.mFollow);
}

template<class Archive> void Escort(Archive* a,void* p,int,RRef*) {          // 0x6dc9f0, 0x6dcbd0
    auto& t=*static_cast<CUnitEscortTask*>(p);
    RRef r{};
    Common(*a,t,&r);
    Flag(*a,t.mWaitForBuild);
    Field(*a,static_cast<WeakPtr<Unit>&>(t.mEscorted),&r);
    Field(*a,t.mPosition,&r);
    Field(*a,t.mReserved,&r);
    Field(*a,t.mLastGoal,&r);
}

template<class Archive> void Guard(Archive* a,void* p,int,RRef*) {           // 0x6e4e10, 0x6e5010
    auto& t=*static_cast<CUnitGuardTask*>(p);
    RRef r{};
    Common(*a,t,&r);
    Flag(*a,t.mFactory);
    Flag(*a,t.mEngineerFactory);
    Flag(*a,t.mEngineerTeam);
    Flag(*a,t.mFerryFactory);
    Flag(*a,t.mFerryTarget);
    Flag(*a,t.mWaitForBuild);
    Field(*a,static_cast<WeakPtr<Unit>&>(t.mGuarded),&r);
    Field(*a,t.mPosition,&r);
    Cell(*a,t.mLastCell);
    Field(*a,t.mReserved,&r);
}
} // namespace

void COMMAND_RegisterGuardTasks() {
    COMMAND_RegisterBuildTasks();
    CUnitCommand::RegisterReflection();
    TARGET_RegisterReflection();
    COORDS_RegisterReflection();
    static BlueprintType<CUnitEscortTask> escort("CUnitEscortTask",".?AVCUnitEscortTask@Moho@@",Describe);
    static BlueprintType<CUnitGuardTask> guard("CUnitGuardTask",".?AVCUnitGuardTask@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitEscortTask> escortFields(Escort<ReadArchive>,Escort<WriteArchive>);
    static SerSaveLoadHelper<CUnitGuardTask> guardFields(Guard<ReadArchive>,Guard<WriteArchive>);
}
} // namespace Moho
