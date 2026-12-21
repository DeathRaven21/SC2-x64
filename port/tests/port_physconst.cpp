#include "../src/moho/PhysConstantsReflect.h"
#include "blueprint_types.h"
#include "physconst_fixture.h"

namespace physconst {
using namespace Moho;
using namespace gpg;
struct Native {
    static inline RType* type=nullptr;
    static void Setup() {
        PHYS_RegisterReflection();
        PHYS_RegisterReflection();
        SER_RunHelpers();
        type=bptest::Describe<SPhysConstants>();
        RRef p=type->NewRef();
        Check(p.mObj && p.mType==type);
        floats::Print(*static_cast<SPhysConstants*>(p.mObj));
        p.Delete();
        alignas(SPhysConstants) unsigned char mem[sizeof(SPhysConstants)]{};
        using Place=RRef*(*)(RRef*,void*);
        reinterpret_cast<Place>(type->mFuncs[3])(&p,mem);
        Check(p.mObj==mem && p.mType==type);
        floats::Print(*static_cast<SPhysConstants*>(p.mObj));
        reinterpret_cast<void(*)(void*)>(type->mFuncs[5])(mem);
        std::puts("");
    }
    static void Save(FILE* f,const Data& d) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        auto p=std::make_unique<SPhysConstants>();
        std::memcpy(p.get(),d.params,sizeof d.params);
        if (d.i%5==0) a.Write(type,p.get(),nullptr);
        else type->mSerSave(&a,p.get(),0,nullptr);
        if (d.i%7==0) p.reset();
        if (d.i%3==0) WritePhysConstants(a,p.get(),nullptr);
        WritePhysConstants(a,p,nullptr);
        WritePhysConstants(a,p.get(),nullptr);
    }
    static void Load(FILE* f,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        SPhysConstants obj{{},1,2};
        if (i%5==0) a.Read(type,&obj,nullptr);
        else type->mSerLoad(&a,&obj,0,nullptr);
        floats::Print(obj);
        auto value=std::make_unique<SPhysConstants>();
        auto* first=i%3 ? nullptr:ReadPhysConstants(a,nullptr);
        ReadPhysConstants(a,value,nullptr);
        Check(bool(value)==bool(i%7));
        Check((i%3 || first==value.get()) && ReadPhysConstants(a,nullptr)==value.get());
        if (value) floats::Print(*value);
    }
    static void Done() {}
};
} // namespace physconst

int main(int argc,char** argv) { return physconst::Cases<physconst::Native>(argc,argv); }
