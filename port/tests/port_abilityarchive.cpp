#include "blueprint_types.h"
#include "jumpser_fixture.h"
#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandAbility.h"
#include "../src/moho/CommandActionReflect.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/gpg/FloatMath.h"
#include "../src/moho/Unit.h"
#include "gpg/Archive.h"

namespace abilityarchive {
using namespace jumpser;
using namespace Moho;
using namespace gpg;
using State=AbilityTaskWeaponState;
using List=std::vector<State>;
using Place=RRef* (*)(RRef*,void*);
using Destroy=void (*)(void*);
static RType *task,*element,*vec,*links;
static const RIndexed* indexer;

static void CheckEntry(const State& state,U n,U i) {
    Check(state.mLabel==Name(n,i) && state.mEnabled==Enabled(n,i));
}
static void Copy(State& item,U n,U i) {
    RRef source=REF_Make(&item),dst{};
    alignas(State) unsigned char buf[sizeof(State)];
    reinterpret_cast<RRef* (*)(RRef*,RRef*)>(element->mFuncs[1])(&dst,&source);
    Check(dst.mObj && dst.mObj!=&item && dst.mType==element);
    CheckEntry(*static_cast<State*>(dst.mObj),n,i);
    dst.Delete();
    reinterpret_cast<RRef* (*)(RRef*,void*,RRef*)>(element->mFuncs[4])(&dst,buf,&source);
    Check(dst.mObj==buf && dst.mType==element);
    CheckEntry(*static_cast<State*>(dst.mObj),n,i);
    reinterpret_cast<Destroy>(element->mFuncs[5])(buf);
}
static void Resize(List& list,U count) {
    indexer->SetCount(&list,count);
    Check(indexer->GetCount(&list)==int(count));
}
static void Fill(List& list,U n) {
    Resize(list,Count(n)+2);
    for (U i=0;i<Count(n);++i) {
        list[i]={Name(n,i),Enabled(n,i)};
        if (!i) Copy(list[i],n,i);
    }
    list.reserve(Count(n)+11);
    Resize(list,Count(n));
    List other;
    list.swap(other);
    Check(list.empty());
    list.swap(other);
    bptest::Lexical(vec,&list);
}
static void Verify(List& list,U n) {
    Check(indexer->GetCount(&list)==int(Count(n)));
    for (U i=0;i<Count(n);++i) {
        auto ref=indexer->SubscriptIndex(&list,int(i));
        Check(ref.mObj==&list[i] && ref.mType==element);
        CheckEntry(*static_cast<State*>(ref.mObj),n,i);
    }
}

struct Effect final : IEffect {
    RType* GetClass() const override { return RTYPE_Of<IEffect>(); }
    RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    void SetParameter(unsigned,float) override { std::abort(); }
};
struct Rules : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};

struct Native {
    Sim sim;
    Unit unit{&sim},target{&sim};
    CUnitCommand cmd;
    EAiResult result=AIRESULT_Unknown;
    Rules rules;
    RAbilityBlueprint bp{"test",&rules};
    Effect effect;
    static void Init() {
        COMMAND_RegisterAbilityTask();
        SER_RunHelpers();
        task=bptest::Describe<CUnitAbilityTask>();
        element=bptest::Describe<State>();
        vec=bptest::Describe<List>();
        links=bptest::Describe<AbilityEffects>();
        indexer=vec->IsIndexed();
        Check(indexer && links->IsIndexed());
        RTYPE_Register(&typeid(Effect),RTYPE_Of<IEffect>(),".?AVIEffect@Moho@@");
        alignas(State) unsigned char buf[sizeof(State)];
        RRef ref{};
        reinterpret_cast<Place>(element->mFuncs[3])(&ref,buf);
        Check(ref.mObj==buf && ref.mType==element);
        CheckEntry(*static_cast<State*>(ref.mObj),0,0);
        reinterpret_cast<Destroy>(element->mFuncs[5])(buf);
        ref=element->NewRef();
        Check(ref.mObj && ref.mType==element);
        CheckEntry(*static_cast<State*>(ref.mObj),0,0);
        ref.Delete();
        reinterpret_cast<Destroy>(task->mFuncs[2])(nullptr);
    }
    static void Finish() { Check(!CommandTaskInstanceCount() && !TaskInstanceCount()); }
    struct Record {
        alignas(CUnitAbilityTask) unsigned char storage[sizeof(CUnitAbilityTask)];
        RRef ref{};
        explicit Record(U n) {
            if (n&1) ref=task->NewRef();
            else reinterpret_cast<Place>(task->mFuncs[3])(&ref,storage);
            Check(ref.mObj && ref.mType==task && !Value().mUnit && !Value().mBlueprint);
        }
        CUnitAbilityTask& Value() { return *static_cast<CUnitAbilityTask*>(ref.mObj); }
        ~Record() {
            if (ref.mObj!=storage) ref.Delete();
            else reinterpret_cast<Destroy>(task->mFuncs[5])(storage);
        }
    };
    template<class A> void Bind(A& a) {
        for (auto root:{REF_Make(&unit),REF_Make(&target),REF_Make(&sim),REF_Make(&cmd),
                        REF_Make(&result),REF_Make(&bp),RRef{&effect,RTYPE_Of<IEffect>()}}) {
            if constexpr (std::is_same_v<A,BinaryWriteArchive>) a.PreRegisterOwned(root);
            else a.PreRegister(root);
        }
    }
    void Save(FILE* file,U n) {
        State value;
        CheckEntry(value,0,0);
        value={Name(n,0),Enabled(n,0)};
        State copy=value;
        value={};
        CheckEntry(copy,n,0);
        std::printf("xz %08x %08x %08x ",floats::Bits(LoadX87(X(n))),0u,floats::Bits(LoadX87(Y(n))));
        Record r(n);
        auto& t=r.Value();
        t.mUnit=&unit;t.mSim=&sim;t.mUnknown24=int(n%5);t.mResultOut=&result;t.mResult=EAiResult(n%4);
        t.mCommand=n&2?&cmd:nullptr;
        t.mTarget.mType=int(n%4);t.mTarget.mEntity.Set(n&4?&target:nullptr);
        t.mTarget.mPosition={X(n),-1,Y(n)};t.mTarget.mBone=int(n%10)-1;t.mTarget.mMobile=n&8;
        t.mBlueprint=n&16?&bp:nullptr;
        t.mSavedCaps=ERuleBPUnitCommandCaps(Caps(n));
        for (U i=0;i<n%5;++i) t.mAbilities.emplace_back(Name(n,i+1),Enabled(n,i+1));
        auto* idx=links->IsIndexed();
        idx->SetCount(&t.mEffects,n%7+2);
        for (U i=0;i<n%7;++i) t.mEffects[i].Set((n+i)%3?&effect:nullptr);
        idx->SetCount(&t.mEffects,n%7);
        AbilityEffects temp;
        t.mEffects.swap(temp);
        Check(t.mEffects.empty());
        t.mEffects.swap(temp);
        bptest::Lexical(links,&t.mEffects);
        Fill(t.mWeapons,n);
        t.mPrimaryLabel=Name(n,14);t.mPushClass=std::uint8_t(n);
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Bind(w);
        if (n%3) task->mSerSave(&w,&t,0,nullptr);
        else w.Write(task,&t,nullptr);
        if (n&2) {
            w.Write(RTYPE_Of<decltype(t.mAbilities)>(),&t.mAbilities,nullptr);
            w.Write(vec,&t.mWeapons,nullptr);
        }
    }
    void Load(FILE* file,U n) {
        Check(!target.Entity::mWeakHead && !effect.mWeakHead);
        Record r(n^1);
        auto& t=r.Value();
        Resize(t.mWeapons,4);
        t.mEffects.emplace_back(&effect);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Bind(a);
        if (n%3) task->mSerLoad(&a,&t,0,nullptr);
        else a.Read(task,&t,nullptr);
        Check(t.mUnit==&unit && t.mSim==&sim && t.mUnknown24==int(n%5));
        Check(t.mResultOut==&result && t.mResult==EAiResult(n%4));
        Check(t.mCommand==(n&2?&cmd:nullptr) && t.mTarget.mType==int(n%4));
        Check(t.mTarget.mEntity.Get()==(n&4?&target:nullptr) && t.mTarget.mPosition.x==X(n));
        Check(t.mTarget.mPosition.y==-1 && t.mTarget.mPosition.z==Y(n));
        Check(t.mTarget.mBone==int(n%10)-1 && t.mTarget.mMobile==bool(n&8));
        Check(t.mBlueprint==(n&16?&bp:nullptr) && U(t.mSavedCaps)==Caps(n));
        Check(t.mAbilities.size()==n%5 && t.mEffects.size()==n%7);
        for (U i=0;i<n%5;++i)
            Check(t.mAbilities[i].mAbilityId==Name(n,i+1) && t.mAbilities[i].mEnabled==Enabled(n,i+1));
        for (U i=0;i<n%7;++i) {
            auto ref=links->IsIndexed()->SubscriptIndex(&t.mEffects,i);
            Check(ref.mObj==&t.mEffects[i] && ref.mType==RTYPE_Of<WeakPtr<IEffect>>());
            Check(&*(t.mEffects.begin()+i)==ref.mObj);
            Check(t.mEffects[i].Get()==((n+i)%3?&effect:nullptr));
        }
        Verify(t.mWeapons,n);
        if (n&2) {
            a.Read(RTYPE_Of<decltype(t.mAbilities)>(),&t.mAbilities,nullptr);
            a.Read(vec,&t.mWeapons,nullptr);
            Verify(t.mWeapons,n);
            Check(t.mAbilities.size()==n%5);
            for (U i=0;i<n%5;++i)
                Check(t.mAbilities[i].mAbilityId==Name(n,i+1) && t.mAbilities[i].mEnabled==Enabled(n,i+1));
        }
        Check(t.mPrimaryLabel==Name(n,14) && t.mPushClass==std::uint8_t(n));
    }
};
} // namespace abilityarchive

int main(int argc,char** argv) {
    return cmdmoveser::Cases<abilityarchive::Native>(argc,argv,"abilityarchive64.tmp");
}