#include "IntelReflect.h"
#include "BoundsReflect.h"
#include "gpg/RVectorType.h"
#include "../gpg/FloatMath.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;

template<class T>
struct IntelType final : RType {
    const char* name;
    IntelType(const char* name,const char* descriptor) : name(name) {
        RTYPE_Register(&typeid(T),this,descriptor);
    }
    const char* GetName() const override { return name; }
    void Init() override {
        mSize=sizeof(T);
        Finish();
    }
};

void SaveDelayed(WriteArchive* a,void* p,int,RRef*) {                           // 0x53b1b0, 0x53ca00
    auto& info=*static_cast<SDelayedSubVizInfo*>(p);
    RRef owner;
    a->Write(RTYPE_Of<Vector3>(),&info.position,&owner);
    a->WriteFloat(LoadX87(info.radius));
    a->WriteInt(info.ticks);
}

void LoadDelayed(ReadArchive* a,void* p,int,RRef*) {                            // 0x53b1a0, 0x53c9a0
    auto& info=*static_cast<SDelayedSubVizInfo*>(p);
    RRef owner;
    a->Read(RTYPE_Of<Vector3>(),&info.position,&owner);
    a->ReadFloat(&info.radius);
    a->ReadInt(&info.ticks);
}

void SaveGrid(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* result) {
    auto& grid=*static_cast<CIntelGrid*>(p);                                   // 0x53b3c0, 0x53b450
    RRef owner;
    a->WritePointer(REF_MakeDynamic(&grid.Map()),kTrackUnowned,&owner);         // 0x53dac0
    a->WriteInt(grid.Step());
    result->mState=kTrackUnowned;
}

STIMap* ReadMap(ReadArchive* a,RRef* owner) {                                  // 0x53d780
    auto* ptr=a->ReadPointer(owner);
    if (!ptr->mObj) return nullptr;
    RRef r=REF_UpcastStatic({ptr->mObj,ptr->mType},RTYPE_Of<STIMap>());
    return static_cast<STIMap*>(r.mObj);
}

void LoadGrid(ReadArchive* a,int,RRef*,SerConstructResult* result) {            // 0x53b540
    RRef owner;
    auto* map=ReadMap(a,&owner);
    int step;
    a->ReadInt(&step);
    if (!map) throw std::runtime_error("CIntelGrid archive has no map");
    auto* grid=new CIntelGrid(*map,step);
    result->SetUnowned(REF_MakeDynamic(grid),0);                               // 0x53d280
}

void DeleteGrid(void* p) { delete static_cast<CIntelGrid*>(p); }                // 0x53cab0
void LoadFields(ReadArchive*,void*,int,RRef*) {}                               // 0x53b600
void SaveFields(WriteArchive*,void*,int,RRef*) {}                              // 0x53b610
} // namespace

void INTELGRID_RegisterReflection() {
    BOUNDS_RegisterReflection();
    static IntelType<STIMap> map("STIMap",".?AVSTIMap@Moho@@");                 // 0x626d00
    static IntelType<SDelayedSubVizInfo> delayed("SDelayedSubVizInfo",".?AUSDelayedSubVizInfo@Moho@@");
    static SerSaveLoadHelper<SDelayedSubVizInfo> records(LoadDelayed,SaveDelayed); // 0x53bdd0
    static IntelType<CIntelGrid> grid("CIntelGrid",".?AVCIntelGrid@Moho@@");    // 0x53b260
    static SerSaveConstructHelper<CIntelGrid> save(SaveGrid);                    // 0x53be30
    static SerConstructHelper<CIntelGrid> load(LoadGrid,DeleteGrid);             // 0x53be90
    static SerSaveLoadHelper<CIntelGrid> fields(LoadFields,SaveFields);          // 0x53bef0
    RTYPE_RegisterVector<SDelayedSubVizInfo>(                                   // 0x53ce90
        ".?AV?$vector@USDelayedSubVizInfo@Moho@@V?$allocator@USDelayedSubVizInfo@Moho@@@std@@@std@@");
}

} // namespace Moho
