#include "cmdops_fixture.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandGuard.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include <memory>

namespace cmdops {
using namespace Moho;
struct Signal final : IAiCommandDispatch {
    U index=0;
    void Wake() override { Show(0x70+index); }
};
struct Watch final : Listener<EUnitCommandQueueStatus> {
    CUnitCommandQueue* queue=nullptr;
    U index=0;
    void OnEvent(EUnitCommandQueueStatus event) override {
        auto* first=queue->Front();
        State(index,U(event),U(queue->mCommands.size()),first?U(first->mConstant.mId):0,
              queue->mDirty,queue->mUnit->mVariable.mUnknown116);
    }
};
struct Spec final : RRuleGameRules {
    EntityCategory modules;
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"UPGRADEMODULE"));return modules;
    }
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Native : CommandTaskFactory {
    Sim sim;
    Unit owner{&sim};
    Spec spec;
    RUnitBlueprint target{"target",&spec};
    CUnitCommand cmds[size];
    Signal wake[2];
    Watch watches[2];
    std::unique_ptr<CUnitCommandQueue> queues[2];
    CUnitCommandQueue* q;
    static void Init() {}
    explicit Native(U round,FILE* log) {
        owner.mConstant.mEntity.value=0x80003000+round;
        owner.mUnitVariable.mUnknown20=static_cast<long long>(round&1)<<46;
        sim.mLogFile=log;
        target.mCategories={"CONSTRUCTION",Category(round)};
        for (U i=0;i<size;++i) {
            auto& cmd=cmds[i];
            cmd.mConstant.mId=int(0x88000000+i);
            cmd.mConstant.mBlueprint=&target;
            cmd.mVariable.mType=EUnitCommandType(Type(round,i));
            cmd.mVariable.mUnknown64=int(1+i);
            cmd.mVariable.mUnknown68=cmd.mVariable.mUnknown6C=-2;
            cmd.mSequence=Sequence(round,i);
            cmd.mDirty=false;cmd.mUnknown14B=true;
        }
        for (U i=0;i<2;++i) {
            queues[i]=std::make_unique<CUnitCommandQueue>(&owner);
            queues[i]->mType=UNITCOMMAND_Attack;
            queues[i]->mLastType=UNITCOMMAND_Teleport;
            wake[i].index=i;
            watches[i].queue=queues[i].get();watches[i].index=i;
            queues[i]->Subscribe(watches[i]);
        }
        owner.mCommandQueue=queues[0].get();
        owner.mAlternateQueue=queues[1].get();
        owner.mDispatch=wake;
        owner.mAlternateDispatch=wake+1;
        Select(0);
    }
    CCommandTask* FactoryBuild(CCommandTask& parent,RUnitBlueprint& bp,CUnitCommand* cmd,Unit* source) override {
        Check(parent.mUnit==&owner && &bp==&target && cmd==&cmds[1] && !source);
        Show(0x609);return nullptr;
    }
    CCommandTask* Upgrade(CCommandTask& parent,RUnitBlueprint& bp) override {
        Check(parent.mUnit==&owner && &bp==&target);
        Show(0x61d);return nullptr;
    }
    void GuardOrders(U i) {
        sim.mCommandTasks=this;
        sim.mRules=&spec;
        if (i%4==1) spec.modules.mSet.Add(0);
        target.mBlueprintOrdinal=0;
        owner.mConstant.mBlueprint=&target;
        owner.mUnitVariable.mFlags68[8]=i&1;
        CUnitGuardTask task;
        task.mUnit=&owner;task.mSim=&sim;task.mFactory=true;
        auto& work=cmds[1];work.mSim=&sim;
        auto& data=work.mVariable;
        data.mType=i%5==0?UNITCOMMAND_Upgrade:UNITCOMMAND_BuildFactory;
        data.mUnknown60=5;
        data.mUnknown64=1+int((i/2)%3);
        Append(1);Append(4);
        task.mUnknown24=3;
        Show(U(task.Execute()));Show(task.mWork.Get()==&work);Show(task.mGuarded.Get()==&owner);
        task.mUnknown24=5;
        task.mResult=i%7==0?AIRESULT_Fail:AIRESULT_Success;
        Show(U(task.Execute()));Show(task.mWork.Get()==nullptr);
        Show(U(data.mUnknown64));Show(work.mDirty);Show(U(q->mCommands.size()));Show(q->Front()==&work);
        Clear();
        task.mUnit=nullptr;
        owner.mUnitVariable.mUnknown20&=~(1ll<<UNITSTATE_GuardBusy);
        data.mType=UNITCOMMAND_Patrol;
        data.mUnknown60=-1;data.mUnknown64=2;
        work.mDirty=false;
    }
    void Select(U index) { q=queues[index].get(); }
    void Reset() { q->ResetDirty();owner.mVariable.mUnknown116=false; }
    void Append(U i) { q->Append(cmds[i]); }
    void Insert(U i,int at) { q->Insert(cmds[i],at); }
    bool RemoveAt(U i) { return q->RemoveAt(i); }
    bool Remove(U i) { return q->Remove(cmds[i]); }
    void Pop() { q->PopFront(); }
    void RotateFront() { q->RotateFront(); }
    bool RotateAt(U index) { return q->RotateAt(index); }
    bool Rotate(U i) { return q->Rotate(cmds[i]); }
    void SetRemaining(U i,int n) { q->SetRemaining(i,n); }
    void Clear() { q->Clear(); }
    void TraceCommands() {
        for (auto& c:cmds) {
            bool attached=!c.mUnits.mMembers.empty();
            if (attached) Check(c.mUnits.mMembers.size()==1 && c.mUnits.mMembers[0]==&owner);
            Command(attached,c.mDirty,c.mUnknown14B,c.mVariable.mUnknown68,c.mVariable.mUnknown6C);
        }
    }
    void Trace() {
        U total=37;
        Show(q->CountFactoryOrders(total));Show(total);
        Show(q->mType);Show(q->mLastType);Show(q->Dirty());Show(q->MarksUnit());
        for (U i=0;i<q->mCommands.size()+1;++i) {
            if (i<q->mCommands.size()) Show(q->At(i)->mConstant.mId);
            Show(q->Remaining(i));
        }
        TraceCommands();
    }
    void Close() {
        for (auto& it:queues) it.reset();
        TraceCommands();
        for (auto& c:cmds) Check(!c.mWeakHead);
        U digest[4]{};
        sim.mSync.Final(digest);
        for (U word:digest) Show(word);
    }
};
} // namespace cmdops

int main(int argc,char** argv) {
    return cmdops::Cases<cmdops::Native>(argc>1?std::atoi(argv[1]):256,"cmdops64.tmp");
}