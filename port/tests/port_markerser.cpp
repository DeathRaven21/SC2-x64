#include "markerrecords_native.h"
#include "grapharchive_native.h"
#include "../src/moho/Sim.h"

namespace markerrecords {
using Utility=AiMarkerUtility;
struct Native : Records {
    Sim sim;
    RType* type;
    Native() {
        Utility::RegisterArchive();
        Utility::RegisterArchive();
        SER_RunHelpers();
        type=bptest::Describe<Utility>();
        auto ref=type->NewRef();
        auto& u=*static_cast<Utility*>(ref.mObj);
        grapharchive::Object(u);
        Check(!u.mSim && u.mMarkers.empty() && u.mTrees.empty() && u.mGraphDistance==10.f);
        Check(REF_UpcastStatic(ref,type).mObj==&u);
        ref.Delete();
        alignas(Utility) unsigned char data[sizeof(Utility)];
        reinterpret_cast<RRef*(*)(RRef*,void*)>(type->mFuncs[3])(&ref,data);
        Check(ref.mObj==data && ref.mType==type && static_cast<Utility*>(ref.mObj)->mMarkers.empty());
        reinterpret_cast<void(*)(void*)>(type->mFuncs[5])(data);
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegisterOwned(REF_MakeDynamic(&sim));
            auto p=std::make_unique<Utility>(i%3 ? &sim:nullptr);
            Check(p->mMarkers.size()==11);
            Fill(p->mMarkers,{i});
            grapharchive::Fill({p->mTrees,p->mGraphDistance},{i+2});
            if (i%4==0) {
                archive_fields::TransferOwned(a,p);
                archive_fields::TransferOwned(a,std::unique_ptr<Utility>{});
            } else if (i%4==1) archive_fields::Field(a,*p);
            else type->mSerSave(&a,p.get(),i%2,nullptr);
            Check(!a.mResets);
        }
    }
    void Load(FILE* f,U n) {
        auto p=std::make_unique<Utility>();
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegister(REF_MakeDynamic(&sim));
            if (i%4==0) {
                archive_fields::TransferOwned(a,p);
                auto empty=std::make_unique<Utility>();
                archive_fields::TransferOwned(a,empty);
                Check(!empty);
            } else if (i%4==1) archive_fields::Field(a,*p);
            else type->mSerLoad(&a,p.get(),i%2,nullptr);
            Check(p && p->mSim==(i%3 ? &sim:nullptr));
            grapharchive::Object(*p);
            Verify(p->mMarkers,{i});
            grapharchive::Verify({p->mTrees,p->mGraphDistance},{i+2});
        }
    }
};
} // namespace markerrecords
int main(int argc,char** argv) {
    return anires::Run<markerrecords::Native>(argc>1?std::atoi(argv[1]):512,"markerser64.tmp");
}
