#include "research_data.h"
#include "ai_brain_lua.h"
#include "blueprint_types.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/ResearchTask.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/STISnapshot.h"
#include <windows.h>

namespace researchtask {
using namespace aibrain64;
struct Native : Host,ICommandSpending {
    Vm game{*this};
    Army& army=game.army;
    CResearchCmdDB db{&sim};
    CEconomy economy{&sim,1,{}};
    std::unique_ptr<ArmyResearchState> owner;
    U ids[4]{};

    void Record(Unit&,const SEconValue&) override { Check(false); }
    void RecordResearch(const std::string& name) override { std::printf("AI[%s] ",name.c_str()); }
    explicit Native(FILE* data=nullptr) {
        game.Initialize(init);
        sim.mResearchCommands=&db;
        sim.mLua=game.L;
        army.mConstant.mIndex=1;
        army.economy=&economy;
        if (data) {
            std::string path,kind;
            Check(bpdata::Read(data,game.L,path,kind) && kind=="ResearchDefinitions");
            lua_setglobal(game.L,"loadedDefs");
        }
        army.LoadResearchDefinitions();
        if (data) return;
        Check(army.mResearch.size()==4);
        U j=0;
        for (auto* name:{"alpha","beta","gamma","delta"}) ids[j++]=army.ResearchId(name);
    }
    void Issue(U id,U boost,bool clear) {
        SResearchCommand order(id,boost);
        order.mUnknown04=1;
        RESEARCH_IssueCommand(sim,order,clear);
    }
    IResearchDispatchImpl* Root() const {
        return dynamic_cast<IResearchDispatchImpl*>(army.GetResearchDispatch());
    }
    U Count() const { return U(army.mResearch.size()); }
    U Find(const std::string& name) const { return army.ResearchId(name); }
    U Stat(const char* key) {
        auto* item=army.stats.Find(key);
        return item ? U(item->mValue.load()):0;
    }
    std::string Callbacks() { return Result(game.vm); }
    void StartCatalog(bool quick,float points) {
        Run(game.vm,"reset()");
        auto& balances=economy.mTotals.mValues[0];
        balances[0]=777.25f;balances[1]=111.5f;balances[2]=points;
        SIM_EnableQuickResearch(sim)=quick;
        owner=std::make_unique<ArmyResearchState>(army);
    }
    void Enqueue(U id) { Issue(id,1,false); }
    Progress Step() {
        sim.mStage994.Tick();
        auto* t=Root()->mThread;
        if (!army.mResearchQueue->Front()) {
            Check(t->mTaskTop==Root());
            return {};
        }
        auto* c=dynamic_cast<CResearchScriptTask*>(t->mTaskTop);
        Check(c && c->mCommand==army.mResearchQueue->Front());
        auto* def=army.FindResearch(c->mTech);
        Check(c->Definition()==def && def->mName==c->mName);
        auto& balance=economy.mTotals.mValues[0];
        return {U(army.mResearchQueue->Commands().size()),c->mTech,U(c->mDuration),
                U(c->mState),U(t->mPending),def->mLevel,def->mFlags,
                {Bits(balance[0]),Bits(balance[1]),Bits(balance[2])}};
    }
    void Begin(U i) {
        Run(game.vm,"reset()");
        for (U j=0;j<3;++j) economy.mTotals.mValues[0][j]=Balance(i,j);
        for (U j=0;j<4;++j) {
            auto* def=army.FindResearch(j);
            def->mLevel=j+i%2;
            def->mFlags=j&2;
        }
        SIM_EnableQuickResearch(sim)=i%3==1;
        game.self.mCommandSpending=i&1 ? this:nullptr;
        owner=std::make_unique<ArmyResearchState>(army);
        Check(Root() && Root()->mQueue==army.mResearchQueue);
        Issue(ids[0],i%4,false);
        Issue(ids[1+(i/4)%3],1,false);
        if (i%10==1) {
            SResearchCommand order(4,1);
            order.mUnknown04=1;
            order.mType=RESEARCHCOMMAND_None;
            army.mResearchQueue->Insert(*db.Create(order),0);
        }
    }
    void Cancel() { army.mResearchQueue->CancelFront(); }
    void Clear() { army.mResearchQueue->Clear(); }
    void Remove() { army.mResearchQueue->PopFront(); }
    void Signal() {
        if (auto* c=army.mResearchQueue->Front()) c->NotifyListeners();
    }
    void Replace() { Issue(ids[3],1,true); }
    void Tick() {
        sim.mStage994.Tick();
        auto* root=Root();
        auto* thread=root->mThread;
        Check(thread && thread->mStage==&sim.mStage994 && thread->mTaskTop);
        Show(thread->mPending);Show(root->mPopNext);
        Show(root->mResult);
        Show(U(army.mResearchQueue->Commands().size()));
        Show(CResearchTask::InstanceCount());
        if (auto* top=thread->mTaskTop;top!=root) {
            auto* child=dynamic_cast<CResearchScriptTask*>(top);
            Check(child && top->mNext==root && child->mResultOut==&root->mResult);
            auto ref=child->GetDerivedObjectRef();
            Check(ref.mObj==child && ref.mType==child->GetClass());
            Check(ref.mType==gpg::RTYPE_Of<CResearchScriptTask>());
            Check(child->mCommand && child->mCommand->mConstant.mWord4==child->mTech);
            Check(child->mDefinition==army.FindResearch(child->mTech));
            Show(child->mTech);Show(child->mDuration);Show(child->mState);
            Show(child->mCommand==army.mResearchQueue->Front());
        }
        for (U j=0;j<4;++j) {
            auto* def=army.FindResearch(j);
            Show(def->mLevel);Show(def->mFlags);
        }
        for (U j=0;j<3;++j) Show(Bits(economy.mTotals.mValues[0][j]));
        Show(U(army.mResearchSync.size()));
        for (const auto& [key,value]:army.mResearchSync) {
            Show(key);Show(value.mWord0);Show(value.mWord4);
        }
    }
    void End() {
        owner.reset();
        sim.mStage994.Tick();
        Check(!army.mResearchQueue && !army.mResearchDispatch);
        Check(!CResearchTask::InstanceCount() && sim.mStage994.mRunning.Empty());
        game.self.mCommandSpending=nullptr;
        for (auto* key:{learned,unlocked,spentMass,spentEnergy}) Show(Stat(key));
        std::printf("%s ",Result(game.vm).c_str());
        army.mResearchSync.clear();
        STISnapshotVectors frame;
        db.Update(false,frame);
        U digest[4]{};
        sim.mSync.Final(digest);
        for (U v:digest) Show(v);
        Check(db.mCommands.empty() && !lua_gettop(game.L));
    }
};

void Reflection() {
    RESEARCH_RegisterTasks();
    gpg::SER_RunHelpers();
    bptest::Describe<EResearchQueueStatus>();
    bptest::Describe<EResearchResult>();
    bptest::Describe<IResearchDispatch>();
    bptest::Describe<Broadcaster<EResearchQueueStatus>>();
    bptest::Describe<Listener<EResearchQueueStatus>>();
    bptest::Describe<Listener<EResearchCommandEvent>>();
    bptest::Describe<CResearchQueue>();
    bptest::Describe<CResearchTask>();
    bptest::Describe<IResearchDispatchImpl>();
    auto* script=bptest::Describe<CResearchScriptTask>();
    {
        IResearchDispatchImpl blank;
        Check(!blank.mThread && !blank.mArmy && !blank.mSim && !blank.mPopNext && !blank.mQueue);
    }
    alignas(CResearchScriptTask) unsigned char buffer[sizeof(CResearchScriptTask)];
    using Place=gpg::RRef*(*)(gpg::RRef*,void*);
    using Destroy=void(*)(void*);
    gpg::RRef ref{};
    reinterpret_cast<Place>(script->mFuncs[3])(&ref,buffer);
    Check(ref.mObj==buffer && ref.mType==script);
    auto* blank=static_cast<CResearchScriptTask*>(ref.mObj);
    Check(!blank->mThread && !blank->mArmy && !blank->mSim && !blank->mCommand);
    Check(!blank->mDuration && !blank->mDefinition && !blank->mTech);
    reinterpret_cast<Destroy>(script->mFuncs[5])(buffer);
    ref=script->NewRef();
    Check(ref.mObj && ref.mType==script);
    ref.Delete();
    ref=script->NewRef();
    delete static_cast<CScriptObject*>(static_cast<CResearchScriptTask*>(ref.mObj));
    auto* iface=new IResearchDispatch;
    delete iface;
    struct Blank final : CResearchTask {
        int Execute() override { return 1; }
    };
    CResearchTask* task=new Blank();
    delete task;
    Check(!CResearchTask::InstanceCount());
    ScriptState vm;
    auto* L=vm.Get();
    auto a=CResearchScriptTask::Metatable(L);
    auto b=CResearchScriptTask::Metatable(L);
    Check(lua_gettop(L)==1 && a.Push() && b.Push() && lua_rawequal(L,-1,-2));
    lua_settop(L,0);
}

void Lifetime() {
    Native test;
    for (auto* state:{"started","complete"}) {
        test.Begin(5);
        auto* queue=test.army.mResearchQueue;
        bool rejected=false;
        try { ArmyResearchState duplicate(test.army); }
        catch (const std::logic_error&) { rejected=true; }
        Check(rejected && test.army.mResearchQueue==queue);
        lua_pushlightuserdata(test.game.L,queue);
        lua_pushcclosure(test.game.L,[](lua_State* L) {
            static_cast<CResearchQueue*>(lua_touserdata(L,lua_upvalueindex(1)))->Clear();
            return 0;
        },1);
        lua_setglobal(test.game.L,"clear_now");
        Run(test.game.vm,std::string("function brain:OnResearchTechnology(name,status) if status=='")+
            state+"' then clear_now() end end");
        for (U j=0;j<6;++j) test.sim.mStage994.Tick();
        Check(!queue->Front() && test.Root()->mThread->mTaskTop==test.Root());
        Check(CResearchTask::InstanceCount()==1);
        Run(test.game.vm,"clear_now=nil");
        test.owner.reset();
        test.sim.mStage994.Tick();
        Check(!CResearchTask::InstanceCount() && test.sim.mStage994.mRunning.Empty());
    }
    test.Begin(2);
    Run(test.game.vm,"function brain:OnResearchTechnology() error('expected') end");
    for (U i=0;i<ticks;++i) test.sim.mStage994.Tick();
    Check(!test.army.mResearchQueue->Front() && !lua_gettop(test.game.L));
    test.owner.reset();
    test.sim.mStage994.Tick();
    test.Begin(1);
    test.Issue(~0u,1,true);
    test.sim.mStage994.Tick();
    Check(!test.army.mResearchQueue->Front());
    for (U j=0;j<3;++j) Check(test.economy.mTotals.mValues[0][j]==Balance(1,j));
    test.owner.reset();
    test.sim.mStage994.Tick();
    Check(!CResearchTask::InstanceCount());
}
} // namespace researchtask

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    researchtask::Reflection();
    if (argc>1 && !std::atoi(argv[1])) return researchtask::Catalogs<researchtask::Native>();
    researchtask::Lifetime();
    return researchtask::Cases<researchtask::Native>(argc>1 ? std::atoi(argv[1]):256);
}
