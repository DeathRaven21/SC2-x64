#include "PhysConstantsReflect.h"
#include "BlueprintType.h"
#include "BoundsReflect.h"

namespace Moho {
using namespace gpg;

namespace {
// Despite the five-float object layout, the two density values are not
// part of the archive. They retain their values on in-place load.
void Load(ReadArchive* a,void* p,int,RRef*) {                                  // 0x788a60
    RRef owner{};
    a->Read(RTYPE_Of<Vector3>(),&static_cast<SPhysConstants*>(p)->mGravity,&owner);
}
void Save(WriteArchive* a,void* p,int,RRef*) {                                 // 0x788ab0, 0x789400
    RRef owner{};
    a->Write(RTYPE_Of<Vector3>(),&static_cast<SPhysConstants*>(p)->mGravity,&owner);
}

SPhysConstants* AsConstants(TrackedPointerInfo& ptr) {
    if (!ptr.mObj) return nullptr;
    return static_cast<SPhysConstants*>(REF_UpcastStatic({ptr.mObj,ptr.mType},
                                        RTYPE_Of<SPhysConstants>()).mObj);
}
} // namespace

void PHYS_RegisterReflection() {
    BOUNDS_RegisterReflection();
    static BlueprintType<SPhysConstants> type("SPhysConstants",".?AUSPhysConstants@Moho@@",
                                              [](auto& t){ t.Defaults(); });
    static SerSaveLoadHelper<SPhysConstants> data(Load,Save);
}

SPhysConstants* ReadPhysConstants(ReadArchive& a,RRef* owner) {
    return AsConstants(*a.ReadPointer(owner));
}

void ReadPhysConstants(ReadArchive& a,std::unique_ptr<SPhysConstants>& out,RRef* owner) {
    auto* ptr=a.ReadPointer(owner);
    auto* value=AsConstants(*ptr);
    if (value) ptr->mState=kTrackOwned;
    if (value!=out.get()) out.reset(value);
}

void WritePhysConstants(WriteArchive& a,SPhysConstants* p,RRef* owner) {
    a.WritePointer(REF_MakeDynamic(p),kTrackUnowned,owner);
}

void WritePhysConstants(WriteArchive& a,const std::unique_ptr<SPhysConstants>& p,RRef* owner) {
    a.WritePointer(REF_MakeDynamic(p.get()),kTrackOwned,owner);
}
} // namespace Moho
