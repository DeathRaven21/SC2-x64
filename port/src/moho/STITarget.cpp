#include "STITarget.h"
#include "BlueprintType.h"
#include "BoundsReflect.h"
#include "gpg/Archive.h"

namespace Moho {
namespace {
using namespace gpg;

template<class T> void Read(ReadArchive* a,T& value) {
    RRef owner{};
    a->Read(RTYPE_Of<T>(),&value,&owner);
}
template<class T> void Write(WriteArchive* a,T& value) {
    RRef owner{};
    a->Write(RTYPE_Of<T>(),&value,&owner);
}

void Load(ReadArchive* a,void* p,int,RRef*) {                                 // 0x612dd0, 0x612fe0
    auto& target=*static_cast<SSTITarget*>(p);
    Read(a,target.mType);
    if (target.mType==STITARGET_Entity) Read(a,target.mEntity);
    else if (target.mType==STITARGET_Position) Read(a,target.mPosition);
}
void Save(WriteArchive* a,void* p,int,RRef*) {                                // 0x612de0, 0x6130a0
    auto& target=*static_cast<SSTITarget*>(p);
    Write(a,target.mType);
    if (target.mType==STITARGET_Entity) Write(a,target.mEntity);
    else if (target.mType==STITARGET_Position) Write(a,target.mPosition);
}
} // namespace

void STITARGET_RegisterReflection() {
    STI_RegisterStates();
    BOUNDS_RegisterReflection();
    static BlueprintType<SSTITarget> type("SSTITarget",".?AUSSTITarget@Moho@@",nullptr);
    static gpg::SerSaveLoadHelper<SSTITarget> serializer(Load,Save);
}
} // namespace Moho
