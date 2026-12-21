#include "IntelHandleArchive.h"
#include "AiReconDB.h"
#include "BlueprintType.h"
#include "IntelReflect.h"
#include "SimReflect.h"
#include "gpg/RSharedPointerType.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using namespace gpg;

template<class T> void ReadOwned(ReadArchive& a,std::unique_ptr<T>& dst,RRef* owner) {
    auto* p=a.ReadPointer(owner);
    T* value=nullptr;
    if (p->mObj) {
        value=static_cast<T*>(REF_UpcastStatic({p->mObj,p->mType},RTYPE_Of<T>()).mObj);
        p->mState=kTrackOwned;
    }
    if (dst.get()!=value) dst.reset(value);
}
template<class T> void Construct(ReadArchive*,int,RRef*,SerConstructResult* result) {
    result->SetUnowned(REF_MakeDynamic(new T),0);                              // 0x89f3f0, 0x89f950
}

void LoadIntel(ReadArchive* a,void* p,int,RRef*) {                            // 0x89eba0
    auto& intel=*static_cast<CIntel*>(p);
    for (auto& sensor:intel.mSensors) {
        RRef owner{};
        ReadSensor(*a,sensor,&owner);
    }
    for (auto& flag:intel.mFlags) {
        a->ReadBool(&flag.available);
        a->ReadBool(&flag.enabled);
    }
}
void SaveIntel(WriteArchive* a,void* p,int,RRef*) {                           // 0x89ec30
    auto& intel=*static_cast<CIntel*>(p);
    for (auto& sensor:intel.mSensors) {
        RRef owner{};
        WriteSensor(*a,sensor.get(),&owner);
    }
    for (auto& flag:intel.mFlags) {
        a->WriteBool(flag.available);
        a->WriteBool(flag.enabled);
    }
}

void LoadPosition(ReadArchive* a,void* p,int,RRef*) {                         // 0x89ff70
    auto& h=*static_cast<CIntelPosHandle*>(p);
    RRef center{},grid{};
    a->Read(RTYPE_Of<gpg::Vector3>(),&h.mCenter,&center);
    a->ReadUInt(&h.mRadius);
    a->ReadBool(&h.mActive);
    SER_ReadShared(*a,h.mGrid,&grid);                                         // 0x68b5e0
    a->ReadInt(&h.mTick);
    a->ReadFloat(&h.mDelay);
}
void SavePosition(WriteArchive* a,void* p,int,RRef*) {                        // 0x8a0010
    auto& h=*static_cast<CIntelPosHandle*>(p);
    RRef center{},grid{};
    a->Write(RTYPE_Of<gpg::Vector3>(),&h.mCenter,&center);
    a->WriteUInt(h.mRadius);
    a->WriteBool(h.mActive);
    SER_WriteShared(*a,h.mGrid,&grid);
    a->WriteInt(h.mTick);
    a->WriteFloat(LoadX87(h.mDelay));
}
} // namespace

// Construction precedes reference resolution. Unbound handles stay inert
// until their simulation and recon database have been read.
struct IntelHandleArchive {
    static void Load(ReadArchive* a,void* p,int,RRef*) {                      // 0x8a00d0
        auto& h=*static_cast<CIntelCounterHandle*>(p);
        RRef sim{},owner{},base{};
        ReadSim(*a,h.mSim,&sim);
        ReadReconDB(*a,h.mOwner,&owner);
        int type;
        a->ReadInt(&type);
        h.mType=EIntel(type);
        a->Read(RTYPE_Of<CIntelPosHandle>(),static_cast<CIntelPosHandle*>(&h),&base);
    }
    static void Save(WriteArchive* a,void* p,int,RRef*) {                     // 0x8a0160
        auto& h=*static_cast<CIntelCounterHandle*>(p);
        RRef sim{},owner{},base{};
        WriteSim(*a,h.mSim,&sim);
        WriteReconDB(*a,h.mOwner,&owner);
        a->WriteInt(int(h.mType));
        a->Write(RTYPE_Of<CIntelPosHandle>(),static_cast<CIntelPosHandle*>(&h),&base);
    }
};

void RECON_RegisterTypes() {
    static BlueprintType<IAiReconDB> base("IAiReconDB",".?AVIAiReconDB@Moho@@",nullptr);
    static BlueprintType<CAiReconDBImpl> impl("CAiReconDBImpl",".?AVCAiReconDBImpl@Moho@@",
        [](BlueprintType<CAiReconDBImpl>& type) {                              // 0x67f8a0
            type.Defaults();
            type.Base<IAiReconDB>();
            type.mVersion=1;
        });
}
void INTEL_RegisterHandles() {
    SIM_RegisterReflection();
    RECON_RegisterTypes();
    INTELGRID_RegisterReflection();
    static BlueprintType<CIntel> intel("CIntel",".?AVCIntel@Moho@@",[](auto& t){t.Defaults();});
    static BlueprintType<CIntelPosHandle> position("CIntelPosHandle",".?AVCIntelPosHandle@Moho@@",nullptr);
    static BlueprintType<CIntelCounterHandle> counter("CIntelCounterHandle",".?AVCIntelCounterHandle@Moho@@",
        [](BlueprintType<CIntelCounterHandle>& t){t.Base<CIntelPosHandle>();});
    static SerSaveLoadHelper<CIntel> group(LoadIntel,SaveIntel);
    static SerConstructHelper<CIntelPosHandle> makePosition(Construct<CIntelPosHandle>,
        [](void* p){delete static_cast<CIntelPosHandle*>(p);});
    static SerConstructHelper<CIntelCounterHandle> makeCounter(Construct<CIntelCounterHandle>,
        [](void* p){delete static_cast<CIntelCounterHandle*>(p);});
    static SerSaveLoadHelper<CIntelPosHandle> positionFields(LoadPosition,SavePosition);
    static SerSaveLoadHelper<CIntelCounterHandle> counterFields(IntelHandleArchive::Load,IntelHandleArchive::Save);
}

void ReadIntel(ReadArchive& a,std::unique_ptr<CIntel>& dst,RRef* owner) {
    ReadOwned(a,dst,owner);                                                    // 0x76a530
}
void WriteIntel(WriteArchive& a,CIntel* src,RRef* owner) {
    a.WritePointer(REF_MakeDynamic(src),kTrackOwned,owner);                    // 0x76a5a0
}
void ReadSensor(ReadArchive& a,std::unique_ptr<CIntelPosHandle>& dst,RRef* owner) {
    ReadOwned(a,dst,owner);                                                    // 0x89ed70
}
void WriteSensor(WriteArchive& a,CIntelPosHandle* src,RRef* owner) {
    a.WritePointer(REF_MakeDynamic(src),kTrackOwned,owner);                    // 0x89ed40
}
void ReadReconDB(ReadArchive& a,IAiReconDB*& db,RRef* owner) {                // 0x8a0370
    auto* p=a.ReadPointer(owner);
    db=p->mObj ? static_cast<IAiReconDB*>(REF_UpcastStatic({p->mObj,p->mType},RTYPE_Of<IAiReconDB>()).mObj)
               : nullptr;
}
void WriteReconDB(WriteArchive& a,IAiReconDB* db,RRef* owner) {               // 0x8a03d0
    a.WritePointer(REF_MakeDynamic(db),kTrackUnowned,owner);
}
} // namespace Moho
