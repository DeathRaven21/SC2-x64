#include "constructionmaps_native.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/Sim.h"

namespace constructionmaps {
using namespace gpg;
struct Native : Maps {
    Sim sim;
    RType* type;
    Native() {
        Utility::RegisterArchive();
        Utility::RegisterArchive();
        SER_RunHelpers();
        type=bptest::Describe<Utility>();
        auto ref=type->NewRef();
        auto& u=*static_cast<Utility*>(ref.mObj);
        auto dynamic=u.GetDerivedObjectRef();
        Check(!u.mInitialized && !u.mSim && dynamic.mObj==&u && u.GetClass()==type && dynamic.mType==type);
        Check(REF_UpcastStatic(ref,type).mObj==&u);
        ref.Delete();
        alignas(Utility) unsigned char data[sizeof(Utility)];
        reinterpret_cast<RRef*(*)(RRef*,void*)>(type->mFuncs[3])(&ref,data);
        Check(ref.mObj==data && ref.mType==type);
        reinterpret_cast<void(*)(void*)>(type->mFuncs[5])(data);
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            attrs.Bind(a);
            a.PreRegisterOwned(REF_MakeDynamic(&sim));
            auto p=std::make_unique<Utility>();
            Fill(*p,{i});
            p->mSim=i%3 ? &sim:nullptr;
            p->mInitialized=i%4!=1;
            if (i%5==0) {
                archive_fields::TransferOwned(a,p);
                archive_fields::TransferOwned(a,std::unique_ptr<Utility>{});
            } else if (i%5==1) archive_fields::Field(a,*p);
            else type->mSerSave(&a,p.get(),i%2,nullptr);
            Check(!a.mResets);
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            attrs.Bind(a);
            a.PreRegister(REF_MakeDynamic(&sim));
            auto p=std::make_unique<Utility>();
            Fill(*p,{i+7});
            if (i%5==0) {
                archive_fields::TransferOwned(a,p);
                auto empty=std::make_unique<Utility>();
                archive_fields::TransferOwned(a,empty);
                Check(!empty);
            } else if (i%5==1) archive_fields::Field(a,*p);
            else type->mSerLoad(&a,p.get(),i%2,nullptr);
            Check(p && p->mSim==(i%3 ? &sim:nullptr) && p->mInitialized==(i%4!=1));
            Verify(*p,{i});
        }
        std::printf("lookups %d\n",attrs.catalog.lookups);
    }
};
} // namespace constructionmaps
int main(int argc,char** argv) {
    return anires::Run<constructionmaps::Native>(argc>1?std::atoi(argv[1]):512,"constructionser64.tmp");
}
