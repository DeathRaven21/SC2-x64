#include "eventser_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AiEventArchive.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/SkirmishBlueprint.h"

namespace eventser {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
using Manager=AiSkirmishEventManager;
using Event=AiSkirmishEvent;
using Action=AiSkirmishResponse;
struct Native : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    CAiBrain brain;
    AiSkirmishBase base;
    RAiSkirmishResponseBlueprint bp{"response",this};
    static void Register() {
        STRATEGY_RegisterEvents();
        STRATEGY_RegisterEvents();
        SER_RunHelpers();
        auto* t=bptest::Describe<Manager>();
        Require(t->mSerLoadConstruct && RTYPE_Of<Event>()->mSerLoadConstruct &&
                RTYPE_Of<Action>()->mSerLoadConstruct);
    }
    static void Finish() {
        Require(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CAiBrain::InstanceCount());
    }
    void Fill(Manager& m,CTaskStage& stage,Plan d) {
        stage.NewThread(&m,false)->mPending=int(d.Delay());
        m.mBrain=d.HasBrain()?&brain:nullptr;
        m.mUnknown1C=d.A(); m.mUnknown20=d.B();
        m.mPeriod=d.Period(); m.mElapsed=d.Elapsed(); m.mNextEvent=d.Cursor();
        for (U j=0;j<d.Count();++j) {
            bp.mEvents.clear();
            for (U k=0;k<d.Size(j);++k) {
                auto& v=bp.mEvents.emplace_back();
                v.mEventType=ESkirmishEventType(d.Index(j,k));
                v.mRepeatType=ESKirmishEventRepeatType(d.Repeat(j,k));
            }
            m.Add(bp);
            auto& r=*m.mResponses.back();
            r.mExhausted=d.Exhausted(j);
            r.mCount=d.Hits(j);
            r.mUnknown0C=d.Tag(j);
            if (!d.Blueprint(j)) r.mBlueprint=nullptr;
            for (U k=0;k<d.Size(j);++k) {
                auto& e=*r.mEvents[k];
                e.mCount=d.Hits(j,k); e.mTriggered=d.Triggered(j,k);
                e.mUnknown0C=d.Tag(j,k);
                e.mBase=d.Base(j,k)?&base:nullptr;
                e.mCategory.mSet.Add(d.Ordinal(j,k));
                e.mSpec.mCategoryString=d.Text(j,k);
                e.mSpec.mResType=d.Text(j,k+1);
            }
        }
    }
    void Verify(Manager& m,CTaskStage& stage,Plan d) {
        Require(m.mThread && m.mThread->mTaskTop==&m && !m.mOwned && m.mThread->mStage==&stage);
        Require(m.mThread->mPending==int(d.Delay()) && m.mBrain==(d.HasBrain()?&brain:nullptr));
        Require(m.mUnknown1C==d.A() && m.mUnknown20==d.B() && m.mPeriod==d.Period() &&
                m.mElapsed==d.Elapsed() && m.mNextEvent==d.Cursor());
        U shift=unsigned(d.Existing());
        Require(m.mResponses.size()==d.Count()+shift);
        if (shift) Require(m.mResponses.front()->mCount==913 && !m.mRepeat.front());
        std::map<int,std::vector<Event*>> entries;
        std::vector<Event*> queue(shift);
        U total=0;
        for (U j=0;j<d.Count();++j) {
            auto& r=*m.mResponses[j+shift];
            Require(r.mEvents.size()==d.Size(j) && r.mBrain==m.mBrain && r.mExhausted==d.Exhausted(j));
            Require(r.mUnknown0C==d.Tag(j) && r.mCount==d.Hits(j) &&
                    r.mBlueprint==(d.Blueprint(j)?&bp:nullptr));
            for (U k=0;k<d.Size(j);++k) {
                auto& e=*r.mEvents[k];
                Require(e.mResponses.size()==1 && e.mResponses[0]==&r);
                Require(e.mCount==d.Hits(j,k) && e.mTriggered==d.Triggered(j,k) && e.mUnknown0C==d.Tag(j,k));
                Require(e.mBase==(d.Base(j,k)?&base:nullptr) && e.mCategory.mSet.Contains(d.Ordinal(j,k)));
                Require(U(e.mSpec.mEventType)==d.Index(j,k) && U(e.mSpec.mRepeatType)==d.Repeat(j,k));
                Require(e.mSpec.mCategoryString==d.Text(j,k) && e.mSpec.mResType==d.Text(j,k+1));
                entries[e.mSpec.mEventType].push_back(&e);
                if (e.mSpec.mRepeatType) queue.push_back(&e);
                ++total;
            }
        }
        Require(m.mOwnedEvents.size()==total && m.mEvents==entries && m.mRepeat==queue);
        if (!shift) { m.Prune(); std::printf(" %u",U(m.mRepeat.size())); }
    }
    template<class A> void CheckAliases(A& a,Manager& m,Plan d) {
        constexpr bool reading=std::is_same_v<A,BinaryReadArchive>;
        auto* action=d.Count()?m.mResponses[unsigned(reading && d.Existing())].get():nullptr;
        auto* trigger=action && !action->mEvents.empty()?action->mEvents.front():nullptr;
        auto* actionAlias=reading?nullptr:action;
        auto* triggerAlias=reading?nullptr:trigger;
        TransferUnowned(a,triggerAlias);
        TransferUnowned(a,actionAlias);
        auto* spec=action?const_cast<RAiSkirmishResponseBlueprint*>(action->mBlueprint):nullptr;
        auto* specAlias=reading?nullptr:spec;
        TransferUnowned(a,specAlias);
        Require(actionAlias==action && triggerAlias==trigger && specAlias==spec);
        if (!trigger) return;
        if constexpr (reading) {
            Event extra;
            extra.mResponses.push_back(nullptr);
            RTYPE_Of<Event>()->mSerLoad(&a,&extra,1,nullptr);
            Action copy;
            RTYPE_Of<Action>()->mSerLoad(&a,&copy,1,nullptr);
            Require(extra.mResponses.size()==2 && !extra.mResponses.front() && extra.mResponses.back()==action);
            Require(copy.mEvents==action->mEvents && copy.mBlueprint==action->mBlueprint);
        } else {
            RTYPE_Of<Event>()->mSerSave(&a,trigger,1,nullptr);
            RTYPE_Of<Action>()->mSerSave(&a,action,1,nullptr);
        }
    }
    template<class A> static void SeparateOwners(A& a,Plan d) {
        std::unique_ptr<Event> e;
        std::unique_ptr<Action> r;
        if constexpr (std::is_same_v<A,BinaryWriteArchive>) {
            if (d.i&1) {
                e=std::make_unique<Event>();
                e->mCount=int(d.A());
            }
            if (d.i&2) {
                r=std::make_unique<Action>();
                r->mCount=d.Hits(1);
            }
            if (e && r) {
                e->mResponses.push_back(r.get());
                r->mEvents.push_back(e.get());
            }
        }
        TransferOwned(a,e);
        TransferOwned(a,r);
        Require(bool(e)==bool(d.i&1) && bool(r)==bool(d.i&2));
        if (e && r) Require(e->mResponses.at(0)==r.get() && r->mEvents.at(0)==e.get());
        if (e) Require(U(e->mCount)==d.A());
        if (r) Require(r->mCount==d.Hits(1));
    }
    template<class A> void Transfer(A& a,CTaskStage& stage,std::unique_ptr<Manager>& m,Plan d) {
        if (d.StageFirst()) Field(a,stage);
        if (d.Owned()) TransferOwned(a,m);
        else if (d.Mode()==2) Field(a,*m);
        else if constexpr (std::is_same_v<A,BinaryWriteArchive>) RTYPE_Of<Manager>()->mSerSave(&a,m.get(),1,nullptr);
        else RTYPE_Of<Manager>()->mSerLoad(&a,m.get(),1,nullptr);
        if (!d.StageFirst()) Field(a,stage);
        CheckAliases(a,*m,d);
        SeparateOwners(a,d);
    }
    void Write(FILE* f,U i) {
        Plan d{i};
        auto m=std::make_unique<Manager>();
        CTaskStage stage;
        Fill(*m,stage,d);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto ref:{REF_MakeDynamic(&stage),REF_MakeDynamic(&brain),REF_MakeDynamic(&base),REF_MakeDynamic(&bp)})
            a.PreRegisterOwned(ref);
        if (!d.Owned()) a.PreRegisterOwned(REF_MakeDynamic(m.get()));
        Transfer(a,stage,m,d);
    }
    void Read(FILE* f,U i) {
        Plan d{i};
        std::unique_ptr<Manager> m;
        CTaskStage stage;
        if (!d.Owned()) m=std::make_unique<Manager>();
        if (d.Existing()) {
            m->mResponses.emplace_back(std::make_unique<Action>())->mCount=913;
            m->mRepeat.push_back(nullptr);
        }
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            for (auto ref:{REF_MakeDynamic(&stage),REF_MakeDynamic(&brain),REF_MakeDynamic(&base),REF_MakeDynamic(&bp)})
                a.PreRegister(ref);
            if (!d.Owned()) a.PreRegister(REF_MakeDynamic(m.get()));
            Transfer(a,stage,m,d);
        }
        Verify(*m,stage,d);
        auto* thread=m->mThread;
        m.reset();
        Require(!thread->mTaskTop);
    }
};
} // namespace eventser

int main(int argc,char** argv) {
    try { return simarmy::Cases<eventser::Native>(argc>1 ? std::atoi(argv[1]):512,"eventser64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"eventser %s\n",e.what()); return 2; }
}
