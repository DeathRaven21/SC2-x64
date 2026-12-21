#pragma once
#include "rootplan_fixture.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/PlatoonTask.h"
#include "../src/moho/PlatoonTaskArchive.h"
#include "../src/moho/Sim.h"

namespace rootplan {
using namespace gpg;
using namespace Moho;

struct Context {
    CUnitCommand commands[2];
    EPlatoonResult outside=EPlatoonResult(0xf8ed4321u);

    CUnitCommand* Command(U k) { return k ? commands+k-1:nullptr; }
    EPlatoonResult* Result(RootPlatoonTask& t,const Sample& d) {
        return d.i/7%3==0 ? nullptr:d.i/7%3==1 ? &t.mResult:&outside;
    }
    template<class Archive,class T> static void Bind(Archive& a,T* p) {
        if constexpr (std::is_same_v<Archive,BinaryReadArchive>) a.PreRegister(REF_Make(p));
        else a.PreRegisterOwned(REF_Make(p));
    }
    template<class Archive> void BindContext(Archive& a,CTaskStage& stage) {
        for (auto& command:commands) Bind(a,&command);
        Bind(a,&outside);
        Bind(a,&stage);
    }
    void Fill(RootPlatoonTask& t,CTaskStage& stage,CPlatoon* platoon,Sim* sim,const Sample& d) {
        t.mPlatoon=platoon;
        t.mSim=sim;
        t.mPhase=int(d.Phase());
        t.mParentResult=Result(t,d);
        for (U k=0;k<d.Size();++k) t.mCommands.emplace_back(Command(d.Command(k)));
        t.mResult=EPlatoonResult(d.Result());
        t.mType=ESkirmishPlatoonTaskType(d.Type());
        if (d.Attached()) {
            auto* thread=stage.NewThread(&t,false);
            thread->mPending=int(d.Delay());
            if (d.Waiting()) thread->StartWaiting();
        }
    }
    void Verify(RootPlatoonTask& t,CTaskStage& stage,CPlatoon* platoon,Sim* sim,const Sample& d,bool owned=false) {
        Require(t.mPlatoon==platoon && t.mSim==sim && t.mFactory==nullptr);
        Require(U(t.mPhase)==d.Phase() && U(t.mResult)==d.Result() && U(t.mType)==d.Type());
        Require(t.mParentResult==Result(t,d));
        Require(t.mCommands.size()==d.Size());
        for (U k=0;k<d.Size();++k) Require(t.mCommands[k].Get()==Command(d.Command(k)));
        auto* thread=t.mThread;
        Require(bool(thread)==d.Attached());
        if (thread) {
            Require(thread->mStage==&stage && thread->mTaskTop==&t && t.mOwned==owned && !t.mNext);
            Require(U(thread->mPending)==d.Delay() && thread->mWaiting==d.Waiting());
        }
        if (d.Resume()) {
            Require(t.Execute()==0);
            Require(t.mType==NoPlatoonTask && !t.mPhase && thread->mWaiting);
        }
    }
    ~Context() { for (auto& command:commands) Require(!command.mWeakHead); }
};
} // namespace rootplan