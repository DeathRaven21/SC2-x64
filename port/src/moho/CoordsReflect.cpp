#include "CoordsReflect.h"
#include "BlueprintType.h"
#include "BoundsReflect.h"
#include "gpg/Archive.h"
#include "../gpg/FloatMath.h"
#include <cstddef>

namespace Moho {
namespace {
using namespace gpg;

void ReadCoords(ReadArchive* a,void* object,int,RRef*) {                       // 0x542a40, 0x5438c0
    auto& p=*static_cast<SCoordsVec2*>(object);
    a->ReadFloat(&p.x);
    a->ReadFloat(&p.z);
}
void WriteCoords(WriteArchive* a,void* object,int,RRef*) {                     // 0x542a70, 0x5438e0
    auto& p=*static_cast<SCoordsVec2*>(object);
    a->WriteFloat(LoadX87(p.x));
    a->WriteFloat(LoadX87(p.z));
}
void ReadCell(ReadArchive* a,void* object,int,RRef*) {                         // 0x542c60, 0x543900
    auto& p=*static_cast<SOCellPos*>(object);
    a->ReadShort(&p.x);
    a->ReadShort(&p.z);
}
void WriteCell(WriteArchive* a,void* object,int,RRef*) {                       // 0x542c90, 0x543920
    auto& p=*static_cast<SOCellPos*>(object);
    a->WriteShort(p.x);
    a->WriteShort(p.z);
}
void ReadGoal(ReadArchive* a,void* object,int,RRef*) {                         // 0x542e80, 0x543940
    auto& p=*static_cast<SNavGoal*>(object);
    RRef first,second,layer;
    a->Read(RTYPE_Of<Rect2i>(),&p.area,&first);
    a->Read(RTYPE_Of<Rect2i>(),&p.excluded,&second);
    a->Read(RTYPE_Of<ELayer>(),&p.layer,&layer);
}
void WriteGoal(WriteArchive* a,void* object,int,RRef*) {                       // 0x542e90, 0x5439f0
    auto& p=*static_cast<SNavGoal*>(object);
    RRef first,second,layer;
    a->Write(RTYPE_Of<Rect2i>(),&p.area,&first);
    a->Write(RTYPE_Of<Rect2i>(),&p.excluded,&second);
    a->Write(RTYPE_Of<ELayer>(),&p.layer,&layer);
}
void ReadPointVector(ReadArchive* a,void* object,int,RRef*) {                  // 0x543070, 0x543ab0
    auto& p=*static_cast<SPointVector*>(object);
    RRef position,velocity;
    a->Read(RTYPE_Of<Vector3>(),&p.position,&position);
    a->Read(RTYPE_Of<Vector3>(),&p.velocity,&velocity);
}
void WritePointVector(WriteArchive* a,void* object,int,RRef*) {                // 0x543080, 0x543b30
    auto& p=*static_cast<SPointVector*>(object);
    RRef position,velocity;
    a->Write(RTYPE_Of<Vector3>(),&p.position,&position);
    a->Write(RTYPE_Of<Vector3>(),&p.velocity,&velocity);
}

void DefineFootprint(BlueprintType<SFootprint>& type) {                        // 0x543260, 0x543bc0
    type.Field<unsigned char>("SizeX",offsetof(SFootprint,mSizeX),nullptr,0);
    type.Field<unsigned char>("SizeZ",offsetof(SFootprint,mSizeZ),nullptr,0);
    type.Field<float>("MaxSlope",offsetof(SFootprint,mMaxSlope),nullptr,0);
    type.Field<float>("MinWaterDepth",offsetof(SFootprint,mMinWaterDepth),nullptr,0);
    type.Field<unsigned char>("OccupancyCaps",offsetof(SFootprint,mOccupancyCaps),nullptr,0);
    type.Field<unsigned char>("Flags",offsetof(SFootprint,mFlags),nullptr,0);
}
// Archive order follows declaration order in DefineFootprint. The final
// four bytes of storage are not read or written.
void ReadFootprint(ReadArchive* a,void* object,int,RRef*) {                    // 0x5432b0, 0x543c20
    auto& p=*static_cast<SFootprint*>(object);
    a->ReadUChar(&p.mSizeX);
    a->ReadUChar(&p.mSizeZ);
    a->ReadFloat(&p.mMaxSlope);
    a->ReadFloat(&p.mMinWaterDepth);
    a->ReadUChar(&p.mOccupancyCaps);
    a->ReadUChar(&p.mFlags);
}
void WriteFootprint(WriteArchive* a,void* object,int,RRef*) {                  // 0x5432c0, 0x543c70
    auto& p=*static_cast<SFootprint*>(object);
    a->WriteUChar(p.mSizeX);
    a->WriteUChar(p.mSizeZ);
    a->WriteFloat(LoadX87(p.mMaxSlope));
    a->WriteFloat(LoadX87(p.mMinWaterDepth));
    a->WriteUChar(p.mOccupancyCaps);
    a->WriteUChar(p.mFlags);
}

template<class T>
void Register(const char* name,const char* descriptor,decltype(&ReadCoords) read,
              decltype(&WriteCoords) write,void (*define)(BlueprintType<T>&)=nullptr) {
    static BlueprintType<T> type(name,descriptor,define);
    static SerSaveLoadHelper<T> serializer(read,write);
}
} // namespace

void COORDS_RegisterReflection() {
    SIM_RegisterEnums();
    BOUNDS_RegisterReflection();
    Register<SCoordsVec2>("SCoordsVec2",".?AUSCoordsVec2@Moho@@",ReadCoords,WriteCoords);
    Register<SOCellPos>("SOCellPos",".?AUSOCellPos@Moho@@",ReadCell,WriteCell);
    Register<SNavGoal>("SNavGoal",".?AUSNavGoal@Moho@@",ReadGoal,WriteGoal);
    Register<SPointVector>("SPointVector",".?AUSPointVector@Moho@@",ReadPointVector,WritePointVector);
    Register<SFootprint>("SFootprint",".?AUSFootprint@Moho@@",ReadFootprint,WriteFootprint,DefineFootprint);
}

} // namespace Moho
