#include "PhysBodyArchive.h"
#include "PhysConstantsReflect.h"
#include "BlueprintType.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using namespace gpg;

void SaveArgs(WriteArchive* a,void* object,int,RRef*,SerSaveConstructResult* out) {
    RRef owner{};
    WritePhysConstants(*a,static_cast<SPhysBody*>(object)->mConstants,&owner); // 0x7869a0
    out->mState=kTrackUnowned;
}
void Construct(ReadArchive* a,int,RRef*,SerConstructResult* out) {            // 0x786b80
    RRef owner{};
    auto* constants=ReadPhysConstants(*a,&owner);
    out->SetUnowned(REF_MakeDynamic(new SPhysBody(constants,{})),0);
}

template<class A,class T> void Field(A& archive,T& value) {
    RRef owner{};
    if constexpr (std::is_same_v<A,ReadArchive>)
        archive.Read(RTYPE_Of<T>(),&value,&owner);
    else
        archive.Write(RTYPE_Of<T>(),&value,&owner);
}

// Falling mass, volume and drag area are absent from the x86 stream.
// Loading in place preserves them. Newly constructed bodies start at 1.
template<class A> void Transfer(A* a,void* object,int,RRef*) {                // 0x787930, 0x787a80
    auto& v=*static_cast<SPhysBody*>(object);
    if constexpr (std::is_same_v<A,ReadArchive>) a->ReadFloat(&v.mMass);
    else a->WriteFloat(LoadX87(v.mMass));
    Field(*a,v.mInverseInertia);
    Field(*a,v.mOffset);
    Field(*a,v.mPosition);
    Field(*a,v.mRotation);
    Field(*a,v.mVelocity);
    Field(*a,v.mAngularMomentum);
}
} // namespace

void PHYS_RegisterBody() {
    PHYS_RegisterReflection();
    TRANSFORM_RegisterReflection();
    static BlueprintType<SPhysBody> body("SPhysBody",".?AUSPhysBody@Moho@@",nullptr);
    static SerSaveConstructHelper<SPhysBody> save(SaveArgs);
    static SerConstructHelper<SPhysBody> create(Construct,[](void* p){delete static_cast<SPhysBody*>(p);});
    static SerSaveLoadHelper<SPhysBody> fields(Transfer<ReadArchive>,Transfer<WriteArchive>);
}

void ReadPhysBody(ReadArchive& a,std::unique_ptr<SPhysBody>& dst,RRef* owner) { // 0x76a670
    auto* ptr=a.ReadPointer(owner);
    SPhysBody* body=nullptr;
    if (ptr->mObj) {
        body=static_cast<SPhysBody*>(REF_UpcastStatic({ptr->mObj,ptr->mType},RTYPE_Of<SPhysBody>()).mObj);
        ptr->mState=kTrackOwned;
    }
    if (body!=dst.get()) dst.reset(body);
}
void WritePhysBody(WriteArchive& a,const std::unique_ptr<SPhysBody>& src,RRef* owner) {
    a.WritePointer(REF_MakeDynamic(src.get()),kTrackOwned,owner);              // 0x76a6e0
}
} // namespace Moho
