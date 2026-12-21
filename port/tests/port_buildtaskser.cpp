#include "blueprint_types.h"
#include "buildhelperser_fixture.h"
#include "../src/moho/BuildTaskReflect.h"
#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandMobileBuild.h"
#include "../src/moho/CommandUpgrade.h"
#include "../src/moho/CommandRepair.h"
#include "../src/moho/FactoryBuild.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "gpg/Archive.h"

namespace buildhelperser {
using namespace Moho;
using namespace gpg;
using Place=RRef* (*)(RRef*,void*);
using Destroy=void (*)(void*);
using Channel=Broadcaster<ECommandEvent>;
using Link=Listener<ECommandEvent>;
using Mobile=CUnitMobileBuildTask;
using Upgrade=CUnitUpgradeTask;
using Repair=CUnitRepairTask;
using Factory=CFactoryBuildTask;

struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 2; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};

struct Native {
    Sim sim;
    Unit builder{&sim},target{&sim};
    Entity wreck{&sim};
    CUnitCommand command;
    CUnitGetBuiltTask parent;
    EAiResult result=AIRESULT_Unknown;
    Spec spec;
    RUnitBlueprint bp{"test-unit",&spec};
    static void Init() {
        COMMAND_RegisterConstructionTasks();
        SER_RunHelpers();
        for (auto* t:{bptest::Describe<Mobile>(),bptest::Describe<Upgrade>(),
                      bptest::Describe<Repair>(),bptest::Describe<Factory>()})
            reinterpret_cast<Destroy>(t->mFuncs[2])(nullptr);
    }
    static void Finish() { Check(!CommandTaskInstanceCount() && !TaskInstanceCount()); }

    template<class T>
    struct Record {
        alignas(T) unsigned char storage[sizeof(T)];
        RRef ref{};
        Channel channel;
        explicit Record(U n) {
            auto* type=RTYPE_Of<T>();
            if (n&1) ref=type->NewRef();
            else {
                std::memset(storage,n&2?0x55:0xaa,sizeof(storage));
                reinterpret_cast<Place>(type->mFuncs[3])(&ref,storage);
                Check(ref.mObj==storage);
            }
            Check(ref.mObj && ref.mType==type && !Get().mUnit);
            Check(REF_UpcastStatic(ref,RTYPE_Of<CCommandTask>()).mObj==static_cast<CCommandTask*>(&Get()));
            if constexpr (std::is_base_of_v<Link,T>)
                Check(REF_UpcastStatic(ref,RTYPE_Of<Link>()).mObj==static_cast<Link*>(&Get()));
            if constexpr (std::is_same_v<T,Mobile>) {
                Check(Get().mOrientation.w==1 && !Get().mBlocked && !Get().mTarget.Get());
                Check(!Get().mSkirt.y1 && !Get().mPosition.x);
            } else if constexpr (std::is_same_v<T,Upgrade>) Check(!Get().mBlueprint && !Get().mReplacement.Get());
            else if constexpr (std::is_same_v<T,Repair>) Check(!Get().mFocus.Get() && !Get().mGuardCount);
            else Check(!Get().mHadCommand && !Get().mParent && !Get().mCommand.Get());
        }
        T& Get() { return *static_cast<T*>(ref.mObj); }
        ~Record() {
            if (ref.mObj==storage) reinterpret_cast<Destroy>(ref.mType->mFuncs[5])(storage);
            else ref.Delete();
            Check(!channel.First());
        }
    };

    template<class T> void Fields(Record<T>& record,U n,bool save) {
        auto& t=record.Get();
        auto assign=[&](auto& field,auto value) {
            if (save) field=value;
            else Check(field==value);
        };
        auto weak=[&](auto& field,auto* value) {
            if (save) field.Set(value);
            else Check(field.Get()==value);
        };
        assign(t.mUnit,&builder);assign(t.mSim,&sim);
        assign(t.mUnknown24,int(n%9));assign(t.mResult,EAiResult(n%4));assign(t.mResultOut,&result);
        if constexpr (std::is_base_of_v<Link,T>) {
            assign(t.mCommand,n&4?&command:nullptr);
            if (save && (n&16)) record.channel.Subscribe(t);
            else if (!save) Check(record.channel.First()==(n&16?static_cast<Link*>(&t):nullptr));
        }
        if constexpr (!std::is_same_v<T,Repair>) {
            assign(t.mBuild.mUnit,&builder);assign(t.mBuild.mSim,&sim);
            assign(t.mBuild.mIncrement,X(n));assign(t.mBuild.mMode,Mode(n));
            assign(t.mBlueprint,n&8?&bp:nullptr);
        }
        if constexpr (std::is_same_v<T,Mobile>) {
            if (save) {
                t.mPosition={X(n),-0.f,Y(n)};
                t.mOrientation={1,Y(n),-0.f,X(n)};
                t.mRallyOffset={3.75f,X(n),-1.5f};
                t.mArea={-31,int(n),int(n+16),281};
                t.mSkirt={X(n),-1.25f,Y(n),4.5f};
            } else {
                Check(t.mPosition.x==X(n) && floats::Bits(t.mPosition.y)==0x80000000u && t.mPosition.z==Y(n));
                Check(t.mOrientation.w==1 && t.mOrientation.x==Y(n) && t.mOrientation.z==X(n));
                Check(t.mRallyOffset.y==X(n) && t.mArea.x0==-31 && t.mArea.x1==int(n+16));
                Check(t.mSkirt.x0==X(n) && t.mSkirt.x1==Y(n) && t.mSkirt.y1==4.5f);
            }
            assign(t.mBlocked,int(n)-71);assign(t.mRetries,int(n*7));
            weak(t.mTarget,n&2?&target:nullptr);weak(t.mWreck,n&32?&wreck:nullptr);
        } else if constexpr (std::is_same_v<T,Upgrade>) {
            weak(t.mReplacement,n&2?&target:nullptr);
        } else if constexpr (std::is_same_v<T,Repair>) {
            assign(t.mRepair.mUnit,&builder);assign(t.mRepair.mSim,&sim);
            assign(t.mRepair.mIncrement,Y(n));assign(t.mGuardCount,n*81473959u);
            weak(t.mTarget,n&1?&target:nullptr);weak(t.mActive,n&2?&builder:nullptr);
            weak(t.mFocus,n&8?&target:nullptr);
            assign(t.mStationary,bool(n&32));assign(t.mAssisting,bool(n&64));
        } else {
            assign(t.mParent,n&2?&parent:nullptr);assign(t.mHadCommand,bool(n&16));
            weak(t.mAssistFactory,n&32?&target:nullptr);
            weak(t.mCommand,n&4?&command:nullptr);
            if (!save) {
                ScopedWeakPtr<CUnitCommand> copy(t.mCommand);
                Check(copy.Get()==t.mCommand.Get() && (!copy.Get() || command.mWeakHead==&copy));
            }
            assign(t.mUnknown80,int(n)-35);
        }
    }
    template<class T,class Archive> void Run(Archive& a,U n) {
        constexpr bool save=std::is_same_v<Archive,BinaryWriteArchive>;
        Record<T> record(n^!save);
        auto& t=record.Get();
        auto* type=record.ref.mType;
        for (RRef r:{REF_Make(&builder),REF_Make(&sim),REF_Make(&command),REF_Make(&target),REF_Make(&wreck),
                     REF_Make(&bp),REF_Make(&parent),REF_Make(&result),record.ref}) {
            if constexpr (save) a.PreRegisterOwned(r);
            else a.PreRegister(r);
        }
        if constexpr (save) {
            Fields(record,n,true);
            if (n%4) type->mSerSave(&a,&t,-1,nullptr);
            else a.Write(type,&t,nullptr);
            if constexpr (std::is_base_of_v<Link,T>) a.Write(RTYPE_Of<Channel>(),&record.channel,nullptr);
        } else {
            if (n%4) type->mSerLoad(&a,&t,-1,nullptr);
            else a.Read(type,&t,nullptr);
            if constexpr (std::is_base_of_v<Link,T>) a.Read(RTYPE_Of<Channel>(),&record.channel,nullptr);
            Fields(record,n,false);
        }
        // Complete teardown without starting a cancellation, death or path update.
        t.mUnknown24=6;
        if constexpr (std::is_same_v<T,Upgrade>) { t.mUnknown24=3;t.mReplacement.Set(&target); }
    }
    template<class A> void Select(A& a,U n) {
        Check(!builder.IUnit::mWeakHead && !target.IUnit::mWeakHead && !command.mWeakHead && !wreck.mWeakHead);
        switch (n&3) {
        case 0: Run<Mobile>(a,n>>2);break;
        case 1: Run<Upgrade>(a,n>>2);break;
        case 2: Run<Repair>(a,n>>2);break;
        case 3: Run<Factory>(a,n>>2);break;
        }
    }
    void Save(FILE* f,U n) { BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));Select(w,n); }
    void Load(FILE* f,U n) { BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));Select(r,n); }
};
} // namespace buildhelperser
int main(int argc,char** argv) {
    return cmdmoveser::Cases<buildhelperser::Native>(argc,argv,"buildtaskser64.tmp");
}
