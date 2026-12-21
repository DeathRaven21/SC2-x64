#include "unitweak_fixture.h"
#include "../src/moho/IUnit.h"
#include "../src/moho/RWeakPtrType.h"
#include <memory>

namespace unitweak {
using namespace Moho;
using namespace gpg;
using Weak=WeakPtr<IUnit>;
using WeakType=RWeakPtrType<IUnit>;

// Check that a nonzero base offset survives the complete round trip.
struct Prefix { virtual ~Prefix()=default; int payload=0; };
struct Derived final : Prefix,IUnit {};
struct DerivedType final : RType {
    DerivedType() { RTYPE_Register(&typeid(Derived),this); }
    const char* GetName() const override { return "TestUnit"; }
    void Init() override {
        Derived sample;
        auto offset=std::uintptr_t(static_cast<IUnit*>(&sample))-std::uintptr_t(&sample);
        Verify(offset>0);
        mSize=sizeof(Derived);
        AddBase({"IUnit",RTYPE_Of<IUnit>(),int(offset)});
        Finish();
    }
};

struct State {
    Weak links[12]{};
    std::unique_ptr<IUnit> units[4];
    RType* weak=RTYPE_Of<Weak>();
    State() {
        units[1]=std::make_unique<IUnit>();
        units[2]=std::make_unique<Derived>();
        units[3]=std::make_unique<Derived>();
    }
    static void Setup() {
        IUNIT_RegisterReflection();
        static DerivedType type;
        SER_RunHelpers();
        auto weak=RTYPE_Of<Weak>();
        auto unit=RTYPE_Of<IUnit>();
        Verify(unit->mSize==sizeof(IUnit) && weak->mSize==sizeof(Weak));
        Verify(weak->mSerLoad && weak->mSerSave && weak->IsIndexed()==weak->IsPointer());
        Verify(!IUnit::FromWeakHead(nullptr));
        std::printf("%s %d %s %d\n",unit->GetName(),unit->mVersion,weak->GetName(),weak->mVersion);
    }
    void Link(unsigned i,unsigned j) { links[i].Set(units[j].get()); }
    void Destroy(unsigned i) { units[i].reset(); }
    unsigned Id(IUnit* target) const {
        for (U i=0;i<4;++i) if (units[i].get()==target) return i;
        std::abort();
    }
    void Trace() {
        auto iface=weak->IsIndexed();
        for (auto& link:links) {
            auto target=link.Get();
            auto id=Id(target);
            auto ref=iface->SubscriptIndex(&link,-7);
            Verify(ref.mObj==dynamic_cast<void*>(target));
            Verify(ref.mType==(id>1 ? RTYPE_Of<Derived>() : RTYPE_Of<IUnit>()));
            Verify(iface->GetCount(&link)==int(id!=0));
            Text(weak->GetLexical({&link,weak}),ref.mObj);
            std::printf("%u",id);
        }
        for (auto& unit:units) {
            std::putchar('/');
            for (auto p=unit ? unit->mWeakHead : nullptr;p;p=p->mNext)
                std::printf("%x",unsigned(static_cast<Weak*>(p)-links));
        }
    }
    void Save(FILE* f) {
        std::shared_ptr<FILE> stream(std::shared_ptr<FILE>{},f);
        BinaryWriteArchive writer(stream);
        for (unsigned i=1;i<4;++i) writer.PreRegisterOwned(REF_MakeDynamic(units[i].get()));
        for (unsigned i=0;i<12;++i) {
            auto& link=links[i];
            if (i%4==0) writer.Write(weak,&link,nullptr);
            else WeakType::WriteTarget(&writer,link.Get(),nullptr);
        }
        writer.Close();
    }
    void Load(FILE* f) {
        std::shared_ptr<FILE> stream(std::shared_ptr<FILE>{},f);
        BinaryReadArchive reader(stream);
        for (unsigned i=1;i<4;++i) reader.PreRegister(REF_MakeDynamic(units[i].get()));
        for (unsigned i=0;i<12;++i) {
            auto& link=links[i];
            if (i%4==0) reader.Read(weak,&link,nullptr);
            else link.Set(WeakType::ReadTarget(&reader,nullptr));
        }
    }
};
} // namespace unitweak

int main(int argc,char** argv) {
    return unitweak::Run<unitweak::State>(argc>1 ? std::atoi(argv[1]) : 256,"unitweak_native.tmp");
}
