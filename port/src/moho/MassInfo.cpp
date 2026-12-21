#include "MassInfo.h"
#include "BlueprintType.h"
#include "CoordsReflect.h"
#include "gpg/Archive.h"
#include "../gpg/FloatMath.h"
#include "GameSort.h"

namespace Moho {
namespace {
using namespace gpg;

void ReadMass(ReadArchive* a,void* object,int,RRef*) {                       // 0x63dc30, 0x64deb0
    auto& info=*static_cast<SMassInfo*>(object);
    RRef position;
    a->Read(RTYPE_Of<SCoordsVec2>(),&info.position,&position);
    a->ReadFloat(&info.score);
}

void WriteMass(WriteArchive* a,void* object,int,RRef*) {                     // 0x63dc40, 0x64df10
    auto& info=*static_cast<SMassInfo*>(object);
    RRef position;
    a->Write(RTYPE_Of<SCoordsVec2>(),&info.position,&position);
    a->WriteFloat(LoadX87(info.score));
}

} // namespace

void SortMassInfo(MassList& values,int budget) {
    GameSort(values.begin(),values.end(),budget);
}

void MASSINFO_RegisterReflection() {
    COORDS_RegisterReflection();
    static BlueprintType<SMassInfo> type("SMassInfo",".?AUSMassInfo@Moho@@",nullptr);
    static SerSaveLoadHelper<SMassInfo> serializer(ReadMass,WriteMass);
}
} // namespace Moho
