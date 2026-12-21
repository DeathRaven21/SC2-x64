#include "blueprint_types.h"
#include "jumpser_fixture.h"
#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandJump.h"
#include "../src/moho/Unit.h"
#include "gpg/Archive.h"

namespace jumpser {
using namespace Moho;
using namespace gpg;
using State=AbilityEnableState;
using List=std::vector<State>;
using Jump=CUnitJumpTask;
using Nav=Broadcaster<EAiNavigatorEvent>;
using Entry=Listener<EAiNavigatorEvent>;
using Place=RRef* (*)(RRef*,void*);
using Destroy=void (*)(void*);
static RType *jump,*element,*vec;
static const RIndexed* indexer;

static void CheckEntry(const State& state,U n,U i) {
    Check(state.mAbilityId==Name(n,i) && state.mEnabled==Enabled(n,i));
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
        list[i]=State(Name(n,i),Enabled(n,i));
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

struct Native {
    Sim sim;
    Unit unit{&sim};
    CUnitCommand cmd;
    CUnitGetBuiltTask parent;
    EAiResult result=AIRESULT_Unknown;
    Native() { unit.mVariable.mUnknown115=true; }
    static void Init() {
        COMMAND_RegisterJumpTask();
        SER_RunHelpers();
        jump=bptest::Describe<Jump>();
        element=bptest::Describe<State>();
        vec=bptest::Describe<List>();
        indexer=vec->IsIndexed();
        Check(indexer);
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
        reinterpret_cast<Destroy>(jump->mFuncs[2])(nullptr);
    }
    static void Finish() { Check(!CommandTaskInstanceCount() && !TaskInstanceCount()); }
    struct Record {
        alignas(Jump) unsigned char storage[sizeof(Jump)];
        RRef ref{};
        Nav channel;
        explicit Record(U n) {
            if (n&1) ref=jump->NewRef();
            else {
                std::memset(storage,n&2?0x55:0xaa,sizeof(storage));
                reinterpret_cast<Place>(jump->mFuncs[3])(&ref,storage);
                Check(ref.mObj==storage);
            }
            Check(ref.mObj && ref.mType==jump);
            auto& task=Get();
            Check(!task.mUnit && !task.mParent && !task.mCommand.Get() && int(task.mMovement)==11);
            Check(task.mAbilities.empty() && !task.mAirborne && !task.mRestore);
            Check(!task.mDestination.x && !task.mDestination.y && !task.mDestination.z);
            Check(REF_UpcastStatic(ref,RTYPE_Of<Entry>()).mObj==static_cast<Entry*>(&task));
        }
        Jump& Get() { return *static_cast<Jump*>(ref.mObj); }
        ~Record() {
            if (ref.mObj==storage) reinterpret_cast<Destroy>(jump->mFuncs[5])(storage);
            else ref.Delete();
            Check(!channel.First());
        }
    };
    void Save(FILE* file,U n) {
        Check(!cmd.mWeakHead);
        Record record(n);
        auto& task=record.Get();
        task.mUnit=&unit;task.mSim=&sim;task.mUnknown24=int(n&3);
        task.mResultOut=&result;task.mResult=EAiResult(n%4);
        task.mParent=n&2?&parent:nullptr;
        if (n&4) task.mCommand.Set(&cmd);
        task.mDistance=Radius(n);
        task.mStillTicks=int(n)-204;
        task.mDestination={X(n),Y(n),-0.f};
        task.mPreviousPosition={-0.f,Y(n),X(n)};
        task.mSavedCaps=ERuleBPUnitCommandCaps(Caps(n));task.mMovement=ERuleBPUnitMovementType(n%11);
        task.mAirborne=n&8;task.mRestore=n&16;
        Fill(task.mAbilities,n);
        if (n&32) record.channel.Subscribe(task);
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (RRef ref:{REF_Make(&unit),REF_Make(&sim),REF_Make(&cmd),REF_Make(&parent),
                       REF_Make(&result),record.ref}) w.PreRegisterOwned(ref);
        if (n%4) jump->mSerSave(&w,&task,Version(n),nullptr);
        else w.Write(jump,&task,nullptr);
        w.Write(RTYPE_Of<Nav>(),&record.channel,nullptr);
    }
    void Load(FILE* file,U n) {
        Check(!cmd.mWeakHead);
        Record record(n^1);
        auto& task=record.Get();
        Resize(task.mAbilities,4);
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (RRef ref:{REF_Make(&unit),REF_Make(&sim),REF_Make(&cmd),REF_Make(&parent),
                       REF_Make(&result),record.ref}) r.PreRegister(ref);
        if (n%4) jump->mSerLoad(&r,&task,Version(n),nullptr);
        else r.Read(jump,&task,nullptr);
        Check(task.mUnit==&unit && task.mSim==&sim && task.mResultOut==&result);
        Check(task.mUnknown24==int(n&3) && task.mResult==EAiResult(n%4));
        Check(task.mParent==(n&2?&parent:nullptr) && task.mCommand.Get()==(n&4?&cmd:nullptr));
        Check(floats::Bits(task.mDistance)==(n%17?floats::Bits(Radius(n)):0x7fc12345u));
        Check(task.mDestination.x==X(n) && task.mPreviousPosition.z==X(n));
        Check(task.mDestination.y==Y(n) && task.mPreviousPosition.y==Y(n));
        Check(floats::Bits(task.mDestination.z)==0x80000000u && floats::Bits(task.mPreviousPosition.x)==0x80000000u);
        Check(task.mStillTicks==int(n)-204 && U(task.mSavedCaps)==Caps(n));
        Check(U(task.mMovement)==(Version(n)>0?n%11:11));
        Check(task.mAirborne==bool(n&8) && task.mRestore==bool(n&16));
        Verify(task.mAbilities,n);
        r.Read(RTYPE_Of<Nav>(),&record.channel,nullptr);
        Check(record.channel.First()==(n&32?static_cast<Entry*>(&task):nullptr));
    }
};
} // namespace jumpser
int main(int argc,char** argv) {
    return cmdmoveser::Cases<jumpser::Native>(argc,argv,"jumpser64.tmp");
}
