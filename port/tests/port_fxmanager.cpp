#include "fxmanager_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/EffectManagerArchive.h"
#include "../src/moho/RuntimeEffect.h"
#include "../src/moho/Sim.h"

namespace fxmanager {
using namespace Moho;
using namespace gpg;

struct Native {
    Sim sim;
    RType* type;
    Native() {
        EFFECT_RegisterManagerArchive();
        EFFECT_RegisterManagerArchive();
        SER_RunHelpers();
        bptest::Describe<IEffectManager>();
        type=bptest::Describe<CEffectManagerImpl>();
        Check(type->mSerSaveConstructArgs && type->mSerLoadConstruct && type->mFuncs[2]);
        Slots(bptest::Describe<IEffect*>());
    }
    void Slots(RType* ptr) {
        CEffectManagerImpl manager(sim);
        IEffect* slot=manager.CreateBeam(nullptr,3);
        auto ref=RPointerType<IEffect>::MakeRef(&slot);
        auto target=RPointerType<IEffect>::ObjectRef(slot);
        auto* indexed=ptr->IsIndexed();
        Check(indexed && indexed==ptr->IsPointer() && indexed->GetCount(&slot)==1);
        Check(indexed->SubscriptIndex(&slot,0).mObj==slot);
        IEffect* copy=nullptr;
        TrackedPointerInfo record;
        record.mObj=target.mObj;
        record.mType=target.mType;
        indexed->AssignPointer(&copy,&record);
        Check(copy==slot && RPointerType<IEffect>::FromRef(ref)==&slot);
        IEffect* place=slot;
        RRef temp{};
        using Place=RRef*(*)(RRef*,void*);
        using PlaceCopy=RRef*(*)(RRef*,void*,RRef*);
        reinterpret_cast<Place>(ptr->mFuncs[3])(&temp,&place);
        Check(temp.mObj==&place && temp.mType==ptr && place==slot);
        place=nullptr;
        reinterpret_cast<PlaceCopy>(ptr->mFuncs[4])(&temp,&place,&ref);
        Check(place==slot && temp.mObj==&place && temp.mType==ptr);
        temp=ptr->NewRef();
        Check(temp.mObj && temp.mType==ptr);
        temp.Delete();
        using Copy=RRef*(*)(RRef*,RRef*);
        reinterpret_cast<Copy>(ptr->mFuncs[1])(&temp,&ref);
        Check(*static_cast<IEffect**>(temp.mObj)==slot);
        temp.Delete();
        slot=nullptr;
        Check(indexed->GetCount(&slot)==0 && ptr->GetLexical(ref)=="NULL");
    }
    void Bind(BinaryWriteArchive& a,RRef ref,bool active=false) {
        a.PreRegisterOwned(ref);
        // Emulate an earlier unowned graph reference, as in the x86 fixture.
        if (active) a.mPointers.at(ref)-=1u<<30;
    }
    void Bind(BinaryReadArchive& a,RRef ref,bool active=false) {
        a.PreRegister(ref);
        if (active) a.mPointers.back().mState=kTrackUnowned;
    }
    template<class A> void Transfer(A& a,Data d) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        Sim* host=d.HasSim() ? &sim:nullptr;
        CEffectManagerImpl staging(sim);
        std::unique_ptr<IEffectManager> m=std::make_unique<CEffectManagerImpl>(host);
        auto* manager=static_cast<CEffectManagerImpl*>(m.get());
        auto& source=read ? staging:*manager;
        Bind(a,REF_MakeDynamic(&sim));
        std::vector<CEffectInstance*> pending,expect;
        if (read && d.Existing()) expect.push_back(manager->CreateBeam(nullptr,-1));
        for (U j=1;j<=d.Count();++j) {
            auto* beam=source.CreateBeam(nullptr,int(j));
            pending.push_back(beam);
            if (d.Expired(j)) source.Destroy(*beam);
            else expect.push_back(beam);
        }
        for (U j=d.Count();j>0;--j)
            Bind(a,REF_MakeDynamic<IEffect>(pending[j-1]),!d.Expired(j));

        if (d.i%8==6) {
            if constexpr (read) {
                SerConstructResult made{};
                type->mSerLoadConstruct(&a,0,nullptr,&made);
                Check(made.mObj && made.mType==type && made.mState==kTrackUnowned && made.mLoadFields);
                auto* tmp=static_cast<CEffectManagerImpl*>(made.mObj);
                if (host) Check(&tmp->GetSim()==host);
                delete tmp;
            } else {
                SerSaveConstructResult state{};
                type->mSerSaveConstructArgs(&a,manager,0,nullptr,&state);
                Check(state.mState==kTrackUnowned && state.mSaveFields);
            }
        }
        if (d.i%8==0) {
            archive_fields::TransferOwned(a,m);
            std::unique_ptr<IEffectManager> empty;
            if (read) empty=std::make_unique<CEffectManagerImpl>(sim);
            archive_fields::TransferOwned(a,empty);
            Check(m && !empty);
            manager=dynamic_cast<CEffectManagerImpl*>(m.get());
        } else if (d.i%8==1) archive_fields::Field(a,*manager);
        else if constexpr (read) type->mSerLoad(&a,manager,0,nullptr);
        else type->mSerSave(&a,manager,0,nullptr);

        Check(manager);
        if (host) Check(&manager->GetSim()==host);
        else {
            bool blocked=false;
            try { manager->GetSim(); }
            catch (const std::logic_error&) { blocked=true; }
            Check(blocked);
        }
        if constexpr (read) {
            for (U j=1;j<=d.Count();++j) {
                auto& entry=a.mPointers[1+d.Count()-j];
                Check(entry.mObj==pending[j-1] && entry.mState==kTrackOwned);
            }
            staging.Collect();
            staging.ForEachEffect([](auto&){ Check(false); });
        }
        manager->Collect();
        std::vector<CEffectInstance*> restored;
        manager->ForEachEffect([&](auto& item){ restored.push_back(&item); });
        Check(restored==expect);
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,{i});
            Check(!a.mResets);
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,{i});
        }
    }
};
} // namespace fxmanager
int main(int argc,char** argv) {
    return anires::Run<fxmanager::Native>(argc>1?std::atoi(argv[1]):512,"fxmanager64.tmp");
}
