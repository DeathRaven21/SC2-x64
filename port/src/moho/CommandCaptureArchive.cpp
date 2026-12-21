#include "CommandActionReflect.h"
#include "BlueprintType.h"
#include "CommandCapture.h"
#include "CommandReclaim.h"
#include "Entity.h"
#include "RWeakPtrType.h"
#include "ArchiveFields.h"
#include "SimEconomyArchive.h"

namespace Moho {
namespace {
using namespace gpg;

// The command broadcaster saves its listener ring. Restore the offset
// of this second base as well as the task base so that a back-reference
// from the command finds the same task that belongs to the thread.
template<class Task> void Describe(BlueprintType<Task>& type) {
    type.Defaults();
    type.template Base<CCommandTask>();
    Task sample;
    auto* listener=static_cast<Listener<ECommandEvent>*>(&sample);
    auto* base=RTYPE_Of<Listener<ECommandEvent>>();
    int offset=int(std::uintptr_t(listener)-std::uintptr_t(&sample));
    type.AddBase({base->GetName(),base,offset});
}

template<class T> void Field(ReadArchive& a,T& item,RRef* r) { a.Read(RTYPE_Of<T>(),&item,r); }
template<class T> void Field(WriteArchive& a,T& item,RRef* r) { a.Write(RTYPE_Of<T>(),&item,r); }

void Scalar(ReadArchive& a,bool& v) { a.ReadBool(&v); }
void Scalar(WriteArchive& a,bool& v) { a.WriteBool(v); }
void Scalar(ReadArchive& a,int& v) { a.ReadInt(&v); }
void Scalar(WriteArchive& a,int& v) { a.WriteInt(v); }
void Scalar(ReadArchive& a,float& v) { a.ReadFloat(&v); }
void Scalar(WriteArchive& a,float& v) { a.WriteFloat(v); }
void Command(ReadArchive& a,CUnitCommand*& p,RRef* r) { p=RWeakPtrType<CUnitCommand>::ReadTarget(&a,r); }
void Command(WriteArchive& a,CUnitCommand* p,RRef* r) { RWeakPtrType<CUnitCommand>::WriteTarget(&a,p,r); }

template<class A, class Task> void Prefix(A& a,Task& t,RRef* owner) {
    Field(a,static_cast<CCommandTask&>(t),owner);
    Command(a,t.mCommand,owner);
    Field(a,static_cast<WeakPtr<Entity>&>(t.mTarget),owner);
}
// 0x6d0830, 0x6d0900 and 0x6f71d0, 0x6f72a0
template<class A,class Task> void Capture(A* a,void* p,int,RRef*) {
    auto& t=*static_cast<Task*>(p);
    RRef owner{};
    Prefix(*a,t,&owner);
    Scalar(*a,t.mActive);
    Scalar(*a,t.mProgress);
    Scalar(*a,t.mRequired);
    Scalar(*a,t.mRange);
}
template<class A> void Reclaim(A* a,void* p,int,RRef*) {                      // 0x6f3d90, 0x6f3ef0
    auto& t=*static_cast<CUnitReclaimTask*>(p);
    RRef owner{};
    Prefix(*a,t,&owner);
    Scalar(*a,t.mPositionOnly);
    Field(*a,t.mPosition,&owner);
    Scalar(*a,t.mActive);
    archive_fields::TransferOwned(*a,t.mRequest);
    Scalar(*a,t.mIncrement);
    Field(*a,t.mYield,&owner);
}
} // namespace

void COMMAND_RegisterCaptureAndReclaim() {
    ECON_RegisterSimArchive();
    static BlueprintType<CUnitCaptureTask> capture("CUnitCaptureTask",".?AVCUnitCaptureTask@Moho@@",Describe);
    static BlueprintType<CUnitSacrificeCaptureTask> sacrifice("CUnitSacrificeCaptureTask",
        ".?AVCUnitSacrificeCaptureTask@Moho@@",Describe);
    static BlueprintType<CUnitReclaimTask> reclaim("CUnitReclaimTask",".?AVCUnitReclaimTask@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitCaptureTask> captureFields(
        Capture<ReadArchive,CUnitCaptureTask>,Capture<WriteArchive,CUnitCaptureTask>);
    static SerSaveLoadHelper<CUnitSacrificeCaptureTask> sacrificeFields(
        Capture<ReadArchive,CUnitSacrificeCaptureTask>,Capture<WriteArchive,CUnitSacrificeCaptureTask>);
    static SerSaveLoadHelper<CUnitReclaimTask> reclaimFields(Reclaim<ReadArchive>,Reclaim<WriteArchive>);
}
} // namespace Moho
