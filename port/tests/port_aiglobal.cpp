#include "aiglobal_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AiGlobalArchive.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"

namespace aiglobal {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
using Global=AiSkirmishGlobalUtility;

struct Native {
    Sim sim;
    Unit units[4];
    CPlatoon groups[4];
    CArmyImpl armies[2];
    static void Register() {
        CArmyImpl::RegisterReflection();
        SKIRMISH_RegisterGlobalArchive();
        SKIRMISH_RegisterGlobalArchive();
        SER_RunHelpers();
        auto* t=bptest::Describe<Global>();
        bptest::Describe<SkirmishPositions>();
        bptest::Describe<std::vector<SkirmishPositions>>();
        bptest::Describe<WeakPtr<CPlatoon>>();
        bptest::Describe<std::vector<ScopedWeakPtr<CPlatoon>>>();
        bptest::Describe<std::vector<ScopedWeakPtr<Unit>>>();
        bptest::Describe<std::vector<SimArmy*>>();
        bptest::Describe<std::vector<CPlatoon*>>();
        bptest::Describe<CPlatoon*>();
        bptest::Describe<SimArmy*>();
        alignas(Global) unsigned char place[sizeof(Global)];
        RRef ref{};
        reinterpret_cast<RRef*(*)(RRef*,void*)>(t->mFuncs[3])(&ref,place);
        Require(ref.mObj==place && ref.mType==t);
        reinterpret_cast<void(*)(void*)>(t->mFuncs[5])(place);
        ref=t->NewRef();
        Require(ref.mType==t && !static_cast<Global*>(ref.mObj)->mSim);
        ref.Delete();
    }
    static void Finish() { Require(!CPlatoon::InstanceCount()); }

    template<class T,class D> static void Pointer(D& target) {
        auto* t=RTYPE_Of<T*>();
        auto* index=t->IsPointer();
        Require(index && index==t->IsIndexed());
        T* value=nullptr;
        auto ref=REF_Make(&value);
        Require(t->GetLexical(ref)=="NULL" && !index->GetCount(&value));
        TrackedPointerInfo tracked;
        tracked.mObj=&target;
        tracked.mType=RTYPE_Of<D>();
        index->AssignPointer(&value,&tracked);
        Require(value==&target && index->GetCount(&value)==1);
        auto obj=index->SubscriptIndex(&value,0);
        Require(obj.mObj==&target && obj.mType==tracked.mType);
        using Place=RRef*(*)(RRef*,void*);
        using Copy=RRef*(*)(RRef*,RRef*);
        using CopyPlace=RRef*(*)(RRef*,void*,RRef*);
        RRef copy{};
        alignas(T*) unsigned char room[sizeof(T*)];
        reinterpret_cast<Place>(t->mFuncs[3])(&copy,room);
        Require(copy.mObj==room && copy.mType==t);
        reinterpret_cast<CopyPlace>(t->mFuncs[4])(&copy,room,&ref);
        Require(copy.mObj==room && *static_cast<T**>(copy.mObj)==value);
        reinterpret_cast<Copy>(t->mFuncs[1])(&copy,&ref);
        Require(copy.mType==t && *static_cast<T**>(copy.mObj)==value);
        copy.Delete();
        t->NewRef().Delete();
    }
    template<class A> void Bind(A& a) {
        auto bind=[&](auto* item){
            auto ref=REF_MakeDynamic(item);
            if constexpr (std::is_same_v<A,BinaryReadArchive>) a.PreRegister(ref);
            else a.PreRegisterOwned(ref);
        };
        bind(&sim);
        for (auto& u:units) bind(&u);
        for (auto& g:groups) bind(&g);
        for (auto& b:armies) bind(&b);
    }

    template<class T,class F> static void Items(std::vector<T>& v,U n,bool read,F visit) {
        auto* t=RTYPE_Of<std::vector<T>>();
        auto* index=t->IsIndexed();
        if (!read) {
            index->SetCount(&v,n+2);
            index->SetCount(&v,n);
            bptest::Lexical(t,&v);
        }
        Require(index->GetCount(&v)==int(n));
        for (U j=0;j<n;++j) {
            auto ref=index->SubscriptIndex(&v,j);
            Require(ref.mObj==&v[j] && ref.mType==RTYPE_Of<T>());
            visit(v[j],j);
        }
    }
    void Fields(Global& u,std::vector<CPlatoon*>& ptrs,Sample d,bool read) {
        auto slot=[&](auto& value,auto expected) {
            if (read) Require(value==expected);
            else value=expected;
        };
        slot(u.mSim,d.Flag(8)?&sim:nullptr);
        slot(u.mActive,d.Flag(0));
        slot(u.mLastGranted,d.Number(0));
        slot(u.mConditionArmy,unsigned(d.Number(1)));
        slot(u.mLastTick,d.Number(2));
        slot(u.mLastExpansionTick,d.Number(3));
        slot(u.mLastPlatoonTick,unsigned(d.Number(4)));
        slot(u.mLandMap,d.Flag(1));
        slot(u.mAmphibiousMap,d.Flag(2));
        slot(u.mResearchRequired,d.Flag(3));
        slot(u.mFogOfWar,d.Flag(4));
        if (read) Require(u.mWaiting.mMembers.size()==d.Waiting());
        for (U i=0;i<d.Waiting();++i) {
            Entity* e=&units[i];
            if (read) Require(u.mWaiting.mMembers[i]==e);
            else u.mWaiting.mMembers.InsertRange(u.mWaiting.mMembers.end(),&e,&e+1);
        }
        Items(u.mPositions,d.Count(1),read,[&](auto& set,U j){
            d.Point(set.center,j,read);
            slot(set.jumps,d.Number(j+3));
            slot(set.step,d.Number(j+8));
            if (!read) set.points.resize(d.Count(j+2));
            Require(set.points.size()==d.Count(j+2));
            U i=0;
            for (auto& p:set.points) d.Point(p,j*7+i++,read);
        });
        if (!read) u.mDepositPoints.resize(d.Count(0));
        Require(u.mDepositPoints.size()==d.Count(0));
        for (U j=0;j<d.Count(0);++j) d.Point(u.mDepositPoints[j],j+6,read);
        Items(u.mExpansionQueue,d.Count(3),read,[&](auto& p,U j) {
            slot(p,d.Army(j)<2?&armies[d.Army(j)]:nullptr);
        });
        Items(u.mPlatoonQueue,d.Count(4),read,[&](auto& p,U j) {
            auto* g=d.Index(j)<4?&groups[d.Index(j)]:nullptr;
            if (read) Require(p.Get()==g);
            else p.Set(g);
            auto* t=RTYPE_Of<WeakPtr<CPlatoon>>();
            auto* index=t->IsPointer();
            Require(index==t->IsIndexed() && index->GetCount(&p)==int(bool(g)));
            auto ref=index->SubscriptIndex(&p,0);
            Require(ref.mObj==g && ref.mType==RTYPE_Of<CPlatoon>());
        });
        Items(u.mPending,d.Count(5),read,[&](auto& p,U j) {
            auto* v=d.Index(j+1)<4?&units[d.Index(j+1)]:nullptr;
            if (read) Require(p.Get()==v);
            else p.Set(v);
        });
        Items(ptrs,d.Count(6),read,[&](auto& p,U j) {
            slot(p,d.Index(j)<4?&groups[d.Index(j)]:nullptr);
        });
    }
    template<class A> void Transfer(A& a,Sample d,bool read) {
        Bind(a);
        if (!d.k) {
            Pointer<CPlatoon>(groups[1]);
            Pointer<SimArmy>(armies[0]);
            ScopedWeakPtr<CPlatoon> weak;
            Require(RTYPE_Of<WeakPtr<CPlatoon>>()->GetLexical(REF_Make(&weak))=="NULL");
        }
        {
            auto v=std::make_unique<Global>();
            std::vector<CPlatoon*> ptrs;
            if (!read) Fields(*v,ptrs,d,false);
            v->mCurrentPlatoon.Set(&groups[3]);
            v->mPlatoonWait=read?33:88;
            if (!d.Mode()) {
                TransferOwned(a,v);
                if (!(d.k%8)) {
                    std::unique_ptr<Global> empty;
                    if (read) empty=std::make_unique<Global>();
                    else Require(REF_UpcastStatic(REF_MakeDynamic(v.get()),RTYPE_Of<Global>()).mObj==v.get());
                    TransferOwned(a,empty);
                    Require(!empty);
                }
            } else if (d.Mode()==1) Field(a,*v);
            else if constexpr (std::is_same_v<A,BinaryReadArchive>)
                RTYPE_Of<Global>()->mSerLoad(&a,v.get(),1,nullptr);
            else RTYPE_Of<Global>()->mSerSave(&a,v.get(),1,nullptr);
            Field(a,ptrs);
            if (read) {
                Require(v->mPlatoonWait==(d.Mode()?33u:0u));
                Require(v->mCurrentPlatoon.Get()==(d.Mode()?&groups[3]:nullptr));
                Fields(*v,ptrs,d,true);
            }
            Field(a,v->mPositions);
            Field(a,v->mExpansionQueue);
            Field(a,v->mPlatoonQueue);
            Field(a,v->mPending);
            if (read) Fields(*v,ptrs,d,true);
            SkirmishPositions extra;
            if (!read) d.Point(extra.center,74,false);
            if constexpr (std::is_same_v<A,BinaryReadArchive>)
                RTYPE_Of<SkirmishPositions>()->mSerLoad(&a,&extra,0,nullptr);
            else RTYPE_Of<SkirmishPositions>()->mSerSave(&a,&extra,0,nullptr);
            if (read) d.Point(extra.center,74,true);
        }
        for (auto& unit:units) Require(!unit.IUnit::mWeakHead);
        for (auto& group:groups) Require(!group.mWeakHead);
    }
    void Write(FILE* file,U i) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Transfer(a,{i},false);
    }
    void Read(FILE* file,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Transfer(a,{i},true);
    }
};
} // namespace aiglobal

int main(int argc,char** argv) {
    try { return simarmy::Cases<aiglobal::Native>(argc>1 ? std::atoi(argv[1]):512,"aiglobal64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"aiglobal %s\n",e.what()); return 2; }
}