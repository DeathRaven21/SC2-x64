#include "../src/moho/CommandDispatchImpl.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "cmdrun_fixture.h"
#include <stdexcept>

namespace cmdrun {
using namespace Moho;
struct Child final : CCommandTask {
    U round,index;
    int runs=0;
    Child(CCommandTask& parent,U n,U i) : CCommandTask(parent),round(n),index(i) {}
    Child(Unit& unit,U n,U i)
        : CCommandTask(nullptr,&unit,unit.mSim,nullptr),round(n),index(i) {}
    int Execute() override {
        int result=mResultOut ? int(*mResultOut):0;
        auto code=ChildStep(round,index,runs,mResultOut?&result:nullptr);
        if (mResultOut) *mResultOut=EAiResult(result);
        return code;
    }
};

struct Rules final : RRuleGameRules {
    EntityCategory upgrade;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"UPGRADEMODULE"));
        return upgrade;
    }
};

struct Native final : CommandTaskServices {
    Rules rules;
    RUnitBlueprint target{"target",&rules};
    Sim sim;
    Unit unit{&sim};
    CUnitCommand cmds[count];
    CUnitCommandIL immediate{&unit};
    CUnitCommandQueue q{&unit},other{&unit};
    std::unique_ptr<IAiCommandDispatchImpl> normal;
    std::unique_ptr<IAiCommandILDispatchImpl> il;
    U round;
    static void Init() {
        {
            IAiCommandDispatchImpl blank;
            Check(!blank.mIssued && blank.mIdle && !blank.mQueue && !blank.Subscribed());
            IAiCommandILDispatchImpl empty;
            Check(!empty.mQueue && !empty.mStage && empty.mTasks.empty());
        }
        CheckClean();
    }
    CCommandTask* CreateTask(CCommandTask* parent,Unit& u,CUnitCommand& cmd) override {
        Check(&u==&unit);
        U index=U(&cmd-cmds);
        Show((parent?0x20:0x40)+index);
        if (parent) return new Child(*parent,round,index);
        if (Skip(round,index)) return nullptr;
        return new Child(unit,round,index);
    }
    void BecameIdle(Unit& u) override { Check(&u==&unit);Show(0x99); }
    void CommandAdded(Unit& u) override { Check(&u==&unit);Show(0x98); }
    explicit Native(U n) : round(n) {
        sim.mRules=&rules;
        sim.mCommandTasks=this;
        unit.mConstant.mEntity.value=n+0x2200;
        unit.mCommandQueue=n%2 ? &other:&q;
        unit.mAlternateQueue=n%2 ? &q:&other;
        unit.mCommandIL=&immediate;
        normal=std::make_unique<IAiCommandDispatchImpl>(unit,n%2 ? &q:nullptr);
        il=std::make_unique<IAiCommandILDispatchImpl>(unit);
        if (n%2) unit.mAlternateDispatch=normal.get();
        else unit.mDispatch=normal.get();
        unit.mDispatchIL=il.get();
        Check(normal->mQueue==&q && il->mQueue==&immediate && q.First()==normal.get());
        for (U i=0;i<count;++i) {
            auto& c=cmds[i];
            c.mSim=&sim;
            c.mConstant.mId=0x1100+i;
            c.mConstant.mBlueprint=&target;
            c.mVariable.mType=EUnitCommandType(Type(n,i));
            c.mVariable.mUnknown60=3;
            c.mVariable.mUnknown64=i ? 1:1+(n/36)%3;
            c.mTarget.mType=Target(n);
            c.mDirty=false;
        }
        unit.mUnitVariable.mFlags68[5]=true;
    }
    ~Native() {
        delete static_cast<IAiCommandDispatch*>(normal.release());
        delete static_cast<IAiCommandILDispatch*>(il.release());
        Check(!q.First());
    }
    void Block(U state) {
        unit.mVariable.mUnknown114=state==1;
        unit.mVariable.mUnknown115=state==2;
        unit.mUnitVariable.mUnknown20=state==3 ? 1ll<<14 : state==4 ? 1ll<<41 : 0;
        unit.mUnitVariable.mFlags68[3]=state==5;
    }
    void Repeat() {
        normal->mIssued=true;
        normal->mResult=AIRESULT_Success;
        unit.mUnitVariable.mFlags68[8]=true;
    }
    void Add(U i) { q.Append(cmds[i]); }
    void AddImmediate(U i) {
        AttachCommand(cmds[i],&unit);
        immediate.Append(cmds+i);
        if (i==6) immediate.Append(nullptr);
        cmds[i].mDirty=false;
    }
    void Cancel() { q.CancelFront(); }
    void Clear() { q.Clear(); }
    void Detach() { unit.mDispatchIL->DetachAll(); }
    void Wake() { normal->Wake(); unit.mDispatchIL->Wake(); }
    void Tick() { sim.mTaskStage.Tick();Trace(); }
    void Trace() {
        auto& t=*normal->mThread;
        auto& u=*il->mThread;
        State(normal->mIssued,normal->mIdle,U(normal->mResult),t.mWaiting,t.mPending,
              t.mTaskTop!=normal.get(),q.mLastType,U(q.mCommands.size()),u.mWaiting,u.mPending,
              U(il->mTasks.size()),U(immediate.mCommands.size()));
        for (auto& slot:q.mCommands) Show(slot.Get()->mConstant.mId);
        for (auto& c:cmds) Entry(!c.mUnits.mMembers.empty(),c.mDirty,c.mVariable.mUnknown64);
    }
    static void CheckClean() {
        Check(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CommandTaskInstanceCount());
    }
};

struct Throws final : CTask {
    explicit Throws(CTaskThread* thread) : CTask(thread) {}
    int Execute() override { delete this; throw 42; }
};

static void Exceptions() {
    {
        Sim sim;
        Unit u{&sim};
        CUnitCommand cmd;
        cmd.mVariable.mType=UNITCOMMAND_Move;
        CUnitCommandQueue q(&u);
        u.mCommandQueue=&q;
        IAiCommandDispatchImpl run(u);
        q.Append(cmd);
        try { sim.mTaskStage.Tick();std::abort(); }
        catch (const std::logic_error&) {}
        Check(!run.mDestroyed && !run.mIssued && q.Front()==&cmd);
        Check(sim.mTaskStage.mRunning.mNext==run.mThread);
    }
    {
        CTaskStage stage;
        auto* thread=new CTaskThread(&stage);
        new Throws(thread);
        try { stage.Tick();std::abort(); }
        catch (int value) { Check(value==42); }
        Check(!thread->mTaskTop && stage.mRunning.mNext==thread);
        stage.Tick();
        Check(stage.mRunning.Empty());
    }
    Native::CheckClean();
}
} // namespace cmdrun

int main(int argc,char** argv) {
    cmdrun::Exceptions();
    return cmdrun::Cases<cmdrun::Native>(argc>1 ? std::atoi(argv[1]):256);
}
