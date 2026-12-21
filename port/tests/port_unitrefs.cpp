#include "unitrefs_fixture.h"
#include "pointer_slot.h"
#include "../src/moho/UnitReferences.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/AnimationManipulator.h"

namespace unitrefs {
using namespace Moho;
using namespace gpg;
using Blips=fastvector<ReconBlip*>;
using Weak=WeakPtr<CAnimationManipulator>;
struct Native {
    ReconBlip blips[4];
    CAnimationManipulator players[2];
    UnitLifecycle life;
    Blips& data=life.mReconBlips;
    ScopedWeakPtr<CAnimationManipulator> link;
    RType *list,*weak,*ptr;
    Native() {
        UNIT_RegisterReferences();
        UNIT_RegisterReferences();
        SER_RunHelpers();
        auto* blip=bptest::Describe<ReconBlip>();
        auto* player=bptest::Describe<CAnimationManipulator>();
        list=bptest::Describe<Blips>();
        weak=bptest::Describe<Weak>();
        ptr=bptest::Describe<ReconBlip*>();
        bptest::CheckObject(&blips[0],blip);
        CScriptObject& script=players[0];
        auto ref=script.GetDerivedObjectRef();
        Check(script.GetClass()==player && ref.mObj==players && ref.mType==player);
        bptest::TestPointerSlot(ptr,blips);
    }
    auto* Get(U n) { return n==4?nullptr:blips+n; }
    void Values(const Data& d) {
        Check(list->IsIndexed()->GetCount(&data)==int(d.Count()));
        bptest::Lexical(list,&data);
        for (U j=0;j<d.Count();++j) {
            auto ref=list->IsIndexed()->SubscriptIndex(&data,j);
            Check(ref.mObj==&data[j] && ref.mType==ptr && data[j]==Get(d.Index(j)));
        }
        auto* idx=weak->IsPointer();
        Check(idx && idx==weak->IsIndexed() && idx->GetCount(&link)==int(d.Player()!=2));
        auto* p=d.Player()==2?nullptr:players+d.Player();
        auto ref=idx->SubscriptIndex(&link,0);
        Check(link.Get()==p && ref.mObj==p && ref.mType==RTYPE_Of<CAnimationManipulator>());
        auto text=weak->GetLexical({&link,weak});
        Check(p ? (text.front()=='[' && text.back()==']'):text=="NULL");
    }
    void Reset() {
        list->IsIndexed()->SetCount(&data,0);
        life.mReconBlips.ResetStorage();
        link.Set(nullptr);
        for (auto& p:players) Check(!static_cast<CScriptObject&>(p).mWeakHead);
    }
    void Save(FILE* f,U i) {
        Data d{i};
        list->IsIndexed()->SetCount(&data,d.Count());
        for (U j=0;j<d.Count();++j) data[j]=Get(d.Index(j));
        link.Set(d.Player()==2?nullptr:players+d.Player());
        Values(d);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& b:blips) a.PreRegisterOwned(REF_MakeDynamic(&b));
        for (auto& p:players) a.PreRegisterOwned(REF_MakeDynamic(&p));
        a.Write(list,&data,nullptr);
        a.Write(weak,&link,nullptr);
        archive_fields::TransferUnowned(a,Get(d.Index(1)));
        archive_fields::TransferUnowned(a,link.Get());
        Reset();
    }
    void Load(FILE* f,U i) {
        Data d{i};
        link.Set(players);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& b:blips) a.PreRegister(REF_MakeDynamic(&b));
        for (auto& p:players) a.PreRegister(REF_MakeDynamic(&p));
        a.Read(list,&data,nullptr);
        a.Read(weak,&link,nullptr);
        ReconBlip* borrowed=nullptr;
        archive_fields::TransferUnowned(a,borrowed);
        Check(borrowed==Get(d.Index(1)));
        CAnimationManipulator* player=nullptr;
        archive_fields::TransferUnowned(a,player);
        Check(player==link.Get());
        Values(d);
        Reset();
    }
};
} // namespace unitrefs
int main(int argc,char** argv) {
    return entityser::Run<unitrefs::Native>(argc>1?std::atoi(argv[1]):512);
}
