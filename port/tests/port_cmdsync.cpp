#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandGroupSync.h"
#include "../src/moho/CommandGroups.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "cmdsync_fixture.h"
#include "gpg/Archive.h"
#include <cstring>

namespace cmdsync {
using namespace Moho;
using namespace gpg;
using Task=CUnitGroupSyncTask;
struct Nav : CAiNavigatorImpl {
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    void AbortMove(bool) override { std::abort(); }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { return -1; }
};
struct Factory : CommandTaskFactory { using CommandTaskFactory::GroupSync; };
static U Pack(SOCellPos cell) { U bytes;std::memcpy(&bytes,&cell,4);return bytes; }
static SOCellPos Cell(U word) { SOCellPos cell;std::memcpy(&cell,&word,4);return cell; }
struct Native : NavigationGroupPlanner {
    const Data& d;
    RType* type=RTYPE_Of<Task>();
    Sim sim;
    Unit units[4];
    Nav nav[4];
    Agent agents[4];
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    std::shared_ptr<NavigationGroup> other=std::make_shared<NavigationGroup>();
    CUnitCommand cmd;
    CUnitCommandQueue q{units};
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,units,&sim,nullptr};
    EAiResult result{};
    static void Init() {
        COMMAND_RegisterGroupSyncTask();SER_RunHelpers();
        auto* type=bptest::Describe<Task>();
        using Place=RRef*(*)(RRef*,void*);
        using Destroy=void(*)(void*);
        alignas(Task) unsigned char raw[sizeof(Task)];
        RRef ref{};
        reinterpret_cast<Place>(type->mFuncs[3])(&ref,raw);
        Check(ref.mObj==raw && ref.mType==type);
        Check(REF_UpcastStatic(ref,RTYPE_Of<CCommandTask>()).mObj==raw);
        reinterpret_cast<Destroy>(type->mFuncs[5])(raw);
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    explicit Native(const Data& inputs):d(inputs) {
        sim.mGroupPlanner=this;sim.mTick=int(d.tick);
        q.mCommands.emplace_back(&cmd);units[0].mCommandQueue=&q;
        for (U i=0;i<4;++i) {
            auto& unit=units[i];unit.mSim=&sim;unit.mConstant.mEntity.value=i+10;
            unit.mNavigationAgent=agents+i;unit.mNavigator=nav+i;
            agents[i].mGroup=group;
            if (i==0 || (d.Mask()>>(i-1)&1)) cmd.mUnits.Insert(&unit);
        }
        group->mFlags=0xf7;group->mSyncFlags=d.flags;
        group->SetSyncTick(d.previous);group->SetSyncReady(d.n%3==1);
        if (!d.First()) agents[0].mGroup.reset();
    }
    void LeaveGroup(NavigationAgent& member) override {
        Show(0x100+U(static_cast<Agent*>(&member)-agents));member.mGroup.reset();
    }
    void State(Task& task) {
        Show(task.mUnknown24);Show(group->mFlags);Show(group->SyncTick());
        Show(group->mSyncFlags);Show(group->SyncReady());Show(Pack(nav[0].GetSyncCell()));
    }
    void Run() {
        Vector3 pos{d.p[0],d.p[1],d.p[2]};
        nav[0].SetSyncCell({14,22});
        auto count=CommandTaskInstanceCount();
        Check(!Factory{}.GroupSync(nullptr,units[0],sim,pos));
        Check(CommandTaskInstanceCount()==count && nav[0].GetSyncCell().x==14);
        nav[0].ClearSyncCell();
        auto* task=CreateGroupSyncTask(d.Parent()?&parent:nullptr,units[0],sim,pos);
        Check(task->mUnit==units && task->mSim==&sim);
        Check(task->mResultOut==(d.Parent()?&parent.mResult:nullptr));
        Check(task->mThread==(d.Parent()?&thread:nullptr));
        Show(Pack(task->mCell));
        task->mUnknown24=d.InitialState();
        for (U i=1;i<4;++i) {
            auto& n=nav[i];
            if (d.states[i-1]==0) n.ClearSyncCell();
            else if (d.states[i-1]==1) n.SetSyncCell(task->mCell);
            else if (d.states[i-1]==2) n.SetSyncCell(Cell(Pack(task->mCell)^0x10000));
            else agents[i].mGroup=other;
        }
        Show(task->Execute());State(*task);
        for (U i=1;i<4;++i) nav[i].SetSyncCell(task->mCell);
        Show(task->Execute());State(*task);
        sim.mTick=int(d.tick+1);
        Show(task->Execute());State(*task);
        Show(task->Execute());State(*task);
        delete task;
        Check(!nav[0].HasSyncCell() && thread.mTaskTop==&parent);
    }
    void Save(FILE* file) {
        auto ref=type->NewRef();auto& t=*static_cast<Task*>(ref.mObj);
        t.mUnit=units;t.mSim=&sim;t.mResultOut=&result;t.mResult=EAiResult(d.n%4);
        t.mUnknown24=d.n%3;t.mCell=Cell(Packed(d.n));
        {
            BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            for (auto r:{REF_Make(units),REF_Make(&sim),REF_Make(&result),ref}) w.PreRegisterOwned(r);
            if (d.n%3) type->mSerSave(&w,&t,0,nullptr);
            else w.Write(type,&t,nullptr);
        }
        ref.Delete();
    }
    void Load(FILE* file) {
        auto ref=type->NewRef();auto& t=*static_cast<Task*>(ref.mObj);
        {
            BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            for (auto p:{REF_Make(units),REF_Make(&sim),REF_Make(&result),ref}) r.PreRegister(p);
            if (d.n%3) type->mSerLoad(&r,&t,0,nullptr);
            else r.Read(type,&t,nullptr);
        }
        Check(t.mUnit==units && t.mSim==&sim && t.mResultOut==&result && t.mResult==EAiResult(d.n%4));
        Check(t.mUnknown24==int(d.n%3) && Pack(t.mCell)==Packed(d.n));
        ref.Delete();
    }
};
} // namespace cmdsync
int main(int argc,char** argv) {
    return cmdsync::Cases<cmdsync::Native>(argc,argv,"cmdsync64.tmp");
}
