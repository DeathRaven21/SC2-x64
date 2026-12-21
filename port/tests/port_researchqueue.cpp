#include "research_db.h"
#include "researchqueue_fixture.h"
#include "../src/moho/CommandDecoder.h"
#include "../src/moho/ResearchQueue.h"
#include <windows.h>
extern "C" {
#include "lua.h"
}

namespace researchqueue {
using namespace Moho;
static lua_State* vm;
struct Observer : Listener<EResearchQueueStatus> {
    CResearchQueue* q;
    U index;
    void OnEvent(EResearchQueueStatus event) override {
        Event(index,U(event),U(q->Commands().size()),U(q->mType),q->mDirty);
        if (index==1) Unsubscribe();
    }
};
struct Native : research64::World {
    CResearchQueue q{armies};
    Observer observers[3];
    Native() : World(vm) {
        armies[0].mResearchQueue=&q;
        for (U i=0;i<3;++i) {
            observers[i].q=&q;
            observers[i].index=i;
            q.Subscribe(observers[i]);
        }
        // The original assumes a valid army index and cannot receive these
        // out-of-range inputs in the differential run.
        Issue(~0u,1,0,false);
        Issue(2,1,0,false);
        Check(db.mCommands.empty() && db.mRemoved.empty());
    }
    void Copies(const ResearchCommandList& middle) {
        const ResearchCommandList source(q.Commands()),empty;
        ResearchCommandList assigned;
        auto* target=source.front().Get();
        auto* first=target->mWeakHead;
        {
            auto temporary=source.front();
            Check(target->mWeakHead==&temporary);
        }
        Check(target->mWeakHead==first);
        for (auto* v:{&source,&middle,&source,&empty,&middle}) {
            assigned=*v;
            Show(U(assigned.size()));Show(U(assigned.capacity()));
            for (auto& link:assigned) {
                auto* entry=link.Get();
                Show(entry->Id().value);
                auto it=std::find_if(assigned.begin(),assigned.end(),
                    [entry](const auto& weak) { return weak.Get()==entry; });
                Check(it!=assigned.end());
                Show(U(it-assigned.begin()));
            }
            for (auto* p=target->mWeakHead;p;p=p->mNext)
                for (U j=0;j<assigned.size();++j) if (p==&assigned[j]) Show(j);
        }
    }
    void Slice() {
        ResearchCommandList copy;
        for (const auto& ref:q.Commands()) InsertWeak(copy,copy.size(),1,ref);
        auto it=copy.erase(copy.begin()+1,copy.end()-1);
        Check(it==copy.begin()+1 && copy.size()==2);
        Copies(copy);
        for (auto& link:copy) Show(link.Get()->Id().value);
        copy.clear();
    }
    U Count() { return U(q.Commands().size()); }
    U Id(U i) { return q.At(i)->Id().value; }
    void Issue(U army,U id,U tech,bool clear) {
        SResearchCommand order(tech,3);
        order.mId.value=id;
        order.mUnknown04=int(army);
        RESEARCH_IssueCommand(sim,order,clear);
    }
    void Submit(U sender,U id,bool clear) {
        sim.mConsole.mSender=sender;
        SResearchCommand order(77,1);
        order.mId.value=id;
        order.mUnknown04=0;
        SimulationCommandSink(sim).IssueResearchCommand(order,clear);
    }
    void Status() {
        Check(q.Front()==q.At(0) && q.Second()==q.At(1) && q.Back()==q.At(Count()-1));
        Check(!q.At(Count()));
        Show(q.mDirty);Show(q.mType);Show(q.mUnknown20);Show(Count());
        Show(U(q.Commands().capacity()));
        Show(U(q.FindId({~0u})));
        for (U i=0;i<Count();++i) {
            auto* c=q.At(i);
            Check(c && c==q.Commands()[i].Get());
            Show(Id(i));Show(c->mConstant.mWord4);Show(c->mConstant.mWord8);Show(c->mArmy==armies);
            Show(U(q.FindId(c->Id())));
        }
        q.mDirty=false;
    }
    void Create(U id) {
        SResearchCommand order(id*5,4);
        order.mId.value=id;
        order.mUnknown04=0;
        db.Create(order);
    }
    void Insert(U id,int index) { q.Insert(*db.Find({id}),index); }
    void Append(U id) { q.Append(*db.Find({id})); }
    void Pop() { q.PopFront(); }
    U RemoveAt(U slot) { return q.RemoveAt(slot); }
    U Remove(U id) { return q.Remove(*db.Find({id})); }
    void RotateFront() { q.RotateFront(); }
    U RotateAt(U slot) { return q.RotateAt(slot); }
    U Rotate(U id) { return q.Rotate(*db.Find({id})); }
    void Clear() { q.Clear(); }
    void Cancel() { q.CancelFront(); }
    void End() {
        STISnapshotVectors frame;
        db.Update(false,frame);
        Show(U(frame.mRemovedResearchIds.size()));
        for (auto id:frame.mRemovedResearchIds) Show(id.value);
        U digest[4]{};
        sim.mSync.Final(digest);
        for (U x:digest) Show(x);
        Show(U(lua_gettop(vm)));
        Check(db.mCommands.empty());
    }
};
} // namespace researchqueue
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    using namespace Moho;
    ScriptState state;
    researchqueue::vm=state.Get();
    CScriptObject::Register(state.Get());
    RESEARCH_RegisterList();
    gpg::SER_RunHelpers();
    ResearchCommandList empty;
    try { InsertWeak(empty,0,0x20000000,{});std::abort(); }
    catch (const std::length_error&) {}
    return researchqueue::Cases<researchqueue::Native>(argc>1 ? std::atoi(argv[1]):256);
}
