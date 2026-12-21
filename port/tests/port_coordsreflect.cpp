#include "../src/moho/CoordsReflect.h"
#include "gpg/Archive.h"
#include "coordsreflect_fixture.h"
#include <type_traits>

namespace coordsreflect {
using namespace gpg;
using namespace Moho;
struct Payload {
    SCoordsVec2 coords;
    SOCellPos cell;
    SNavGoal goal;
    SPointVector point;
    SFootprint footprint;
    std::array<void*,5> Parts() { return {&coords,&cell,&goal,&point,&footprint}; }
};
static_assert(std::is_trivially_copyable_v<Payload> && sizeof(Payload)==sizeof(Words));
static std::array<RType*,5> types;
struct Native {
    static void Setup() {
        COORDS_RegisterReflection();
        SER_RunHelpers();
        types={RTYPE_Of<SCoordsVec2>(),RTYPE_Of<SOCellPos>(),RTYPE_Of<SNavGoal>(),
               RTYPE_Of<SPointVector>(),RTYPE_Of<SFootprint>()};
        for (auto* t:types) {
            Check(t && t->mSerSave && t->mSerLoad);
            Describe(t->GetName(),t->mSize,t->mVersion);
            for (auto& field:t->mFields)
                Field(field.mName,field.mType->GetName(),field.mOffset,field.mV,field.mDesc!=nullptr);
            for (void* f:t->mFuncs) Check(!f);
        }
    }
    static void Finish() {}
    static void Save(FILE* file,const Words& input) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Payload v;
        std::memcpy(&v,input.data(),sizeof v);
        auto parts=v.Parts();
        for (int i=0;i<5;++i) a.Write(types[i],parts[i],nullptr);
        for (int i=0;i<5;++i) types[i]->mSerSave(&a,parts[i],0,nullptr);
        a.WriteShort(v.cell.x);
        a.WriteShort(v.cell.z);
        a.Write(RTYPE_Of<Rect2i>(),&v.goal.area,nullptr);
        a.Write(RTYPE_Of<ELayer>(),&v.goal.layer,nullptr);
        a.Write(RTYPE_Of<Rect2i>(),&v.goal.excluded,nullptr);
        a.Write(RTYPE_Of<ELayer>(),&v.goal.layer,nullptr);
    }
    static void Load(FILE* file) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Payload v{};
        auto parts=v.Parts();
        U last=0xdeadbeef;
        std::memcpy(&v.footprint.mMaxWaterDepth,&last,sizeof last);
        for (int i=0;i<5;++i) a.Read(types[i],parts[i],nullptr);
        Check(!std::memcmp(&v.footprint.mMaxWaterDepth,&last,sizeof last));
        floats::Print(v);
        v={};
        last=0x33221100;
        std::memcpy(&v.footprint.mMaxWaterDepth,&last,sizeof last);
        for (int i=0;i<5;++i) types[i]->mSerLoad(&a,parts[i],0,nullptr);
        Check(!std::memcmp(&v.footprint.mMaxWaterDepth,&last,sizeof last));
        floats::Print(v);
        v={};
        a.ReadShort(&v.cell.x);
        a.ReadShort(&v.cell.z);
        a.Read(RTYPE_Of<Rect2i>(),&v.goal.area,nullptr);
        a.Read(RTYPE_Of<ELayer>(),&v.goal.layer,nullptr);
        floats::Print(v);
        a.Read(RTYPE_Of<Rect2i>(),&v.goal.excluded,nullptr);
        a.Read(RTYPE_Of<ELayer>(),&v.goal.layer,nullptr);
        floats::Print(v);
    }
};
} // namespace coordsreflect

int main(int argc,char** argv) {
    return coordsreflect::Run<coordsreflect::Native>(argc,argv,"coordsreflect64.tmp");
}
