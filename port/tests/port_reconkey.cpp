#include "reconkey_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/ReconArchive.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/ArchiveFields.h"

namespace reconkey {
using namespace Moho;
using namespace gpg;
using List=std::vector<ReconBlip*>;

struct Native {
    std::unique_ptr<Entity> sources[2]{std::make_unique<Entity>(),std::make_unique<Entity>()};
    ReconBlip contacts[3];
    Entity* Source(U n) { return n ? sources[n-1].get() : nullptr; }
    ReconBlip* Contact(U n) { return n ? &contacts[n-1] : nullptr; }
    static void Register() {
        RECON_RegisterKeys();
        SER_RunHelpers();
        bptest::Describe<SReconKey>();
        bptest::Describe<ReconBlipMap>();
        bptest::Describe<List>();
    }
    static void Finish() {}
    void Fill(CAiReconDBImpl& db,const Sample& d) {
        for (U j=0;j<d.Count();++j) {
            SReconKey key(d.Id(j));
            key.mSource.Set(Source(d.Owner(j)));
            db.mBlips.emplace(key,Contact(d.Contact(j)));
        }
        auto* idx=RTYPE_Of<List>()->IsIndexed();
        idx->SetCount(&db.mOrdered,d.Size()+4);
        idx->SetCount(&db.mOrdered,d.Size());
        for (U j=0;j<d.Size();++j) {
            auto ref=idx->SubscriptIndex(&db.mOrdered,j);
            Require(ref.mObj==&db.mOrdered[j] && ref.mType==RTYPE_Of<ReconBlip*>());
            db.mOrdered[j]=Contact(d.Contact(j+1));
        }
    }
    void Write(FILE* file,U i) {
        CAiReconDBImpl db;
        Sample d{i};
        Fill(db,d);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto& e:sources) a.PreRegisterOwned(REF_Make(e.get()));
        for (auto& b:contacts) a.PreRegisterOwned(REF_Make(&b));
        SReconKey single(d.Id(5));
        a.Write(RTYPE_Of<SReconKey>(),&single,nullptr);
        archive_fields::TransferUnowned(a,Contact(d.Contact(4)));
        a.Write(RTYPE_Of<ReconBlipMap>(),&db.mBlips,nullptr);
        a.Write(RTYPE_Of<List>(),&db.mOrdered,nullptr);
    }
    void Read(FILE* file,U i) {
        CAiReconDBImpl db;
        Sample d{i};
        Fill(db,{i+1});
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            for (auto& e:sources) a.PreRegister(REF_Make(e.get()));
            for (auto& b:contacts) a.PreRegister(REF_Make(&b));
            SReconKey single;
            a.Read(RTYPE_Of<SReconKey>(),&single,nullptr);
            Require(!single.mSource.Get() && single.mId.value==d.Id(5));
            ReconBlip* ptr=nullptr;
            archive_fields::TransferUnowned(a,ptr);
            Require(ptr==Contact(d.Contact(4)));
            a.Read(RTYPE_Of<ReconBlipMap>(),&db.mBlips,nullptr);
            a.Read(RTYPE_Of<List>(),&db.mOrdered,nullptr);
        }
        auto it=db.mBlips.begin();
        for (U j:d.Order()) {
            Require(it!=db.mBlips.end() && it->first.mSource.Get()==Source(d.Owner(j)));
            Require(it->first.mId.value==d.Id(j) && it->second==Contact(d.Contact(j)));
            ++it;
        }
        auto lower=db.mBlips.lower_bound(d.Id(5));
        Require(lower==db.mBlips.end() || lower->first.mId.value>=d.Id(5));
        auto* type=RTYPE_Of<List>();
        Require(it==db.mBlips.end() && U(type->IsIndexed()->GetCount(&db.mOrdered))==d.Size());
        for (U j=0;j<d.Size();++j) Require(db.mOrdered[j]==Contact(d.Contact(j+1)));
        bptest::Lexical(RTYPE_Of<ReconBlipMap>(),&db.mBlips);
        bptest::Lexical(type,&db.mOrdered);
        for (auto& e:sources) e.reset();
        for (const auto& item:db.mBlips) {
            Require(!item.first.mSource.Get() && db.mBlips.count(item.first.mId.value)>0);
        }
    }
};
} // namespace reconkey

int main(int argc,char** argv) {
    try { return simarmy::Cases<reconkey::Native>(argc>1 ? std::atoi(argv[1]):512,"reconkey64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"reconkey %s\n",e.what()); return 2; }
}
