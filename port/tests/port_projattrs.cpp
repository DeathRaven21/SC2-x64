#include "../src/moho/ProjectileAttributes.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "gpg/Archive.h"
#include "blueprint_types.h"
#include "projattrs_fixture.h"

namespace projattrs {
using namespace Moho;
using namespace gpg;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native {
    Spec spec;
    RProjectileBlueprint bp{"shell",&spec};
    CProjectileAttributes fields;
    EProjectileImpactEvent event{};
    RType *type,*enumType;
    Native() {
        CProjectileAttributes::RegisterReflection();
        SER_RunHelpers();
        type=bptest::Describe<CProjectileAttributes>();
        enumType=bptest::Describe<EProjectileImpactEvent>();
    }
    void Trace() {
        Check(!fields.mBlueprint || fields.mBlueprint==&bp);
        Print(U(fields.mBlueprint!=nullptr));
        Print(fields.mMaxZigZag);Print(fields.mZigZagFrequency);
        Print(fields.mDetonateAboveHeight);Print(fields.mDetonateBelowHeight);
        if (fields.mBlueprint) {
            Print(fields.MaxZigZag());Print(fields.ZigZagFrequency());
            Print(fields.DetonateAboveHeight());Print(fields.DetonateBelowHeight());
        }
        Print(event);
    }
    void Set(const U* bits,U i,U value) {
        auto& p=bp.mPhysics;
        p.mMaxZigZag=floats::FromBits(bits[4]);
        p.mZigZagFrequency=floats::FromBits(bits[5]);
        p.mDetonateAboveHeight=floats::FromBits(bits[6]);
        p.mDetonateBelowHeight=floats::FromBits(bits[7]);
        event=EProjectileImpactEvent(int(value));
        fields=i%7 ? CProjectileAttributes(bp) : CProjectileAttributes();
        Trace();
        fields.mMaxZigZag=floats::FromBits(bits[0]);
        fields.mZigZagFrequency=floats::FromBits(bits[1]);
        fields.mDetonateAboveHeight=floats::FromBits(bits[2]);
        fields.mDetonateBelowHeight=floats::FromBits(bits[3]);
        Trace();
    }
    void Save(FILE* f,U i) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&bp));
        if (i%3) type->mSerSave(&a,&fields,0,nullptr);
        else a.Write(type,&fields,nullptr);
        a.Write(enumType,&event,nullptr);
    }
    void Load(FILE* f,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(REF_MakeDynamic(&bp));
        event={};fields={};
        if (i%3) type->mSerLoad(&a,&fields,0,nullptr);
        else a.Read(type,&fields,nullptr);
        a.Read(enumType,&event,nullptr);
        Trace();
    }
};
} // namespace projattrs
int main(int argc,char** argv) {
    return projattrs::Cases<projattrs::Native>(argc,argv,"projattrs64.tmp");
}
