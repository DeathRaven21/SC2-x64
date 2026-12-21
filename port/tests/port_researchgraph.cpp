#include "researchgraph_fixture.h"
#include "research_archive.h"
#include "../src/moho/ResearchTaskArchive.h"
#include "../src/moho/ResearchTask.h"
#include "../src/moho/RWeakPtrType.h"
#include <windows.h>
extern "C" {
#include <lua.h>
}

namespace researchgraph {
using namespace research64;
using namespace gpg;
using Channel=Broadcaster<EResearchQueueStatus>;
using Dispatch=IResearchDispatchImpl;
using Child=CResearchScriptTask;
static RType *qType,*dispType;

struct Native : Root {
    Native() { Require(!vm.Run(table,"@fixture")); }
    static void Register() {
        RESEARCH_RegisterTaskArchive();
        RegisterRoot();
        qType=bptest::Describe<CResearchQueue>();
        dispType=bptest::Describe<Dispatch>();
        bptest::Describe<Child>();
        bptest::Describe<CResearchTask>();
        Require(qType->mSerSaveConstructArgs && qType->mSerSave && qType->mSerLoadConstruct);
        Require(dispType->mSerSave && RTYPE_Of<Child>()->mSerSave);
    }
    static void Finish() {
        Require(!CResearchCommand::InstanceCount() && !CResearchTask::InstanceCount());
    }
    void Drop(CResearchCmdDB* db,CResearchQueue* q,Dispatch* disp) {
        RRef{q,qType}.Delete();
        if (disp) RRef{disp,dispType}.Delete();
        sim.mStage994.Tick();
        Require(sim.mStage994.mRunning.Empty() && sim.mStage994.mWaiting.Empty());
        delete db;
        sim.mResearchCommands=nullptr;
        Finish();
    }
    Dispatch* MakeStack(CResearchQueue* q,const Sample& s) {
        auto* d=new Dispatch;
        d->mArmy=&army;
        d->mSim=&sim;
        d->mState=int(s.Value(2));
        d->mResult=EResearchResult(s.Value(3));
        d->mPopNext=s.index&1;
        d->mQueue=q;
        if (s.Active()) {
            d->Start();
            auto* t=d->mThread;
            auto* child=new Child;
            CTask::Attach(child,t,true);
            t->mPending=s.index%19;
            if (s.Waiting()) t->StartWaiting();
            child->mArmy=&army;
            child->mSim=&sim;
            child->mState=s.Mode()-6;
            child->mResultOut=&d->mResult;
            child->mResult=EResearchResult(s.Value(4));
            child->mCommand=q->Front();
            child->mCommand->Subscribe(*child);
            child->mName=s.Name();
            if (s.index&4) {
                lua_getglobal(vm.Get(),"data");
                child->mData=LuaObject(vm.Get(),-1);
                lua_pop(vm.Get(),1);
            }
            child->mDuration=int(s.Value(5));
            child->mTech=s.Value(0);
        }
        return d;
    }
    template<class T> static void Put(BinaryWriteArchive& a,T* p) {
        RRef owner{};
        a.WritePointer(REF_Make(p),kTrackOwned,&owner);
    }
    template<class T> static T* Take(BinaryReadArchive& a) {
        RRef owner{};
        auto* info=a.ReadPointer(&owner);
        Require(info && info->mType==RTYPE_Of<T>() && info->mObj);
        info->mState=kTrackOwned;
        return static_cast<T*>(info->mObj);
    }
    void Write(FILE* file,const Sample& s) {
        auto* db=sim.mResearchCommands=new CResearchCmdDB(&sim);
        auto* q=new CResearchQueue(&army);
        for (U j=0;j<s.Count();++j) {
            auto* c=new CResearchCommand;
            c->mSim=&sim;
            c->mConstant.mId.value=50-j;
            c->mConstant.mWord4=s.Value(j);
            db->mCommands.emplace(c->Id().value,c);
            c->Attach(&army,q->mCommands);
        }
        q->mType=EResearchCommandType(s.index&1);
        q->mUnknown20=s.Value(1);
        q->mDirty=false;
        auto* d=s.HasThread() ? MakeStack(q,s):nullptr;
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Kore::LuaArchive session(a,vm.Get());
        Bind(a);
        a.PreRegisterOwned(REF_Make(&sim.mStage994));
        if (s.DbFirst()) Put(a,db);
        if (!s.Mode() || s.Mode()>=6) Put(a,q);
        else if (s.Mode()==1) a.Write(qType,q,nullptr);
        else {
            SerSaveConstructResult out;
            qType->mSerSaveConstructArgs(&a,q,0,nullptr,&out);
            Require(out.mState==kTrackUnowned && out.mSaveFields);
            qType->mSerSave(&a,q,0,nullptr);
        }
        if (s.Legacy()) dispType->mSerSave(&a,d,0,nullptr);
        if (s.Active()) {
            Put(a,d);
            a.Write(RTYPE_Of<CTaskStage>(),&sim.mStage994,nullptr);
        }
        if (!s.DbFirst()) Put(a,db);
        auto ref=REF_Make(q);
        Require(ref.mObj==q && ref.mType==qType);
        if (d) {
            ref=REF_MakeDynamic(d);
            Require(ref.mObj==d && ref.mType==dispType);
            ref=REF_Make(&d->mResult);
            Require(ref.mObj==&d->mResult && ref.mType==RTYPE_Of<EResearchResult>());
        }
        RRef owner{};
        for (bool live:{s.Active(),false}) {
            auto* c=live?q->Front():nullptr;
            auto* child=live?dynamic_cast<Child*>(d->mThread->mTaskTop):nullptr;
            RWeakPtrType<CResearchQueue>::WriteTarget(&a,live?q:nullptr,&owner);
            RWeakPtrType<Listener<EResearchQueueStatus>>::WriteTarget(&a,live?d:nullptr,&owner);
            RWeakPtrType<EResearchResult>::WriteTarget(&a,live?&d->mResult:nullptr,&owner);
            RWeakPtrType<Listener<EResearchCommandEvent>>::WriteTarget(&a,child,&owner);
            RWeakPtrType<CResearchCommand>::WriteTarget(&a,c,&owner);
            RWeakPtrType<CResearchCommand>::WriteTarget(&a,c,&owner);
        }
        a.Write(RTYPE_Of<Channel>(),static_cast<Channel*>(q),&owner);
        Drop(db,q,d);
    }
    void Read(FILE* file,const Sample& s) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Kore::LuaArchive session(a,vm.Get());
        Bind(a);
        a.PreRegister(REF_Make(&sim.mStage994));
        auto* db=s.DbFirst()?Take<CResearchCmdDB>(a):nullptr;
        CResearchQueue* q;
        Dispatch* d=nullptr;
        if (!s.Mode() || s.Mode()>=6) q=Take<CResearchQueue>(a);
        else if (s.Mode()==1) {
            q=new CResearchQueue(&army);
            q->mDirty=false;
            a.Read(qType,q,nullptr);
        } else {
            SerConstructResult out;
            qType->mSerLoadConstruct(&a,0,nullptr,&out);
            Require(out.mType==qType && out.mState==kTrackUnowned && out.mLoadFields);
            q=static_cast<CResearchQueue*>(out.mObj);
            q->mDirty=false;
            qType->mSerLoad(&a,q,0,nullptr);
        }
        if (s.Legacy()) {
            SerConstructResult out;
            dispType->mSerLoadConstruct(&a,0,nullptr,&out);
            Require(out.mType==dispType && out.mState==kTrackUnowned && out.mLoadFields);
            d=static_cast<Dispatch*>(out.mObj);
            dispType->mSerLoad(&a,d,0,nullptr);
        }
        if (s.Active()) {
            d=Take<Dispatch>(a);
            a.Read(RTYPE_Of<CTaskStage>(),&sim.mStage994,nullptr);
        }
        if (!s.DbFirst()) db=Take<CResearchCmdDB>(a);
        sim.mResearchCommands=db;
        Require(q->mArmy==&army && q->mUnknown20==s.Value(1));
        Require(db->mCommands.size()==s.Count() && q->Commands().size()==s.Count());
        Show(q->mType);Show(q->mUnknown20);Show(q->mDirty);Show(U(db->mCommands.size()));
        for (U j=0;j<s.Count();++j) {
            auto* c=q->At(j);
            Require(c && c->mConstant.mWord4==s.Value(j) && db->Find(c->Id())==c);
            Show(c->Id().value);Show(c->mConstant.mWord4);
        }
        Require(bool(q->First())==s.HasThread());
        if (s.HasThread()) {
            Require(!q->Next(*q->First()));
            auto* t=d->mThread;
            Require(d->mArmy==&army && d->mSim==&sim && d->mQueue==q);
            Require(t && t->mStage==&sim.mStage994 && q->First()==d);
            Show(d->mState);Show(d->mResult);Show(d->mPopNext);
            Show(t->mPending);Show(t->mWaiting);
            if (s.Active()) {
                auto* c=q->Front();
                auto* child=dynamic_cast<Child*>(t->mTaskTop);
                Require(child && child->CTask::mNext==d && child->mResultOut==&d->mResult);
                Require(child->mCommand==c && c->First()==child && !child->mDefinition);
                Require(child->mName==s.Name());
                Show(child->mState);Show(child->mResult);Show(child->mDuration);Show(child->mTech);
                Show(!!child->mData.State());
                if (s.index&4) {
                    Require(child->mData.Push());
                    lua_setglobal(vm.Get(),"loaded");
                    Require(!vm.Run(checkTable,"@check"));
                }
                army.mResearch.emplace(child->mTech,ResearchDef(child->mName));
                Require(child->Definition()==&army.mResearch.at(child->mTech));
                c->NotifyListeners();
                Require(!child->mState && !t->mPending && !t->mWaiting);
            }
        }
        RRef owner{};
        for (bool live:{s.Active(),false}) {
            auto* c=live?q->Front():nullptr;
            auto* child=live?dynamic_cast<Child*>(d->mThread->mTaskTop):nullptr;
            Require(RWeakPtrType<CResearchQueue>::ReadTarget(&a,&owner)==(live?q:nullptr));
            Require(RWeakPtrType<Listener<EResearchQueueStatus>>::ReadTarget(&a,&owner)==(live?d:nullptr));
            Require(RWeakPtrType<EResearchResult>::ReadTarget(&a,&owner)==(live?&d->mResult:nullptr));
            Require(RWeakPtrType<Listener<EResearchCommandEvent>>::ReadTarget(&a,&owner)==child);
            Require(RWeakPtrType<CResearchCommand>::ReadTarget(&a,&owner)==c);
            Require(RWeakPtrType<CResearchCommand>::ReadTarget(&a,&owner)==c);
        }
        a.Read(RTYPE_Of<Channel>(),static_cast<Channel*>(q),&owner);
        Drop(db,q,d);
    }
};
} // namespace researchgraph

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return researchgraph::Cases<researchgraph::Native>(
        argc>1 ? std::atoi(argv[1]):256,"researchgraph64.tmp");
}
