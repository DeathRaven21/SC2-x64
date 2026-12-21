#include "simretrieve_native.h"
#include "simlaunch_fixture.h"
#include "../src/moho/CommandCarrierLaunch.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandGuard.h"

namespace launch {
struct Sortie : RunFlight {
    using RunFlight::RunFlight;
    CCommandDB commands{&s};
    CUnitCarrierLaunch* launch=nullptr;
    void Launch(Selection selection,Cell goal) {
        s.mCommandManager=&commands;
        cargo.mCommands.clear();
        auto& parent=drive.command[1];
        parent.mResult=AIRESULT_Unknown;
        s.mTaskStage.NewThread(&parent,false);
        order.mUnits.mMembers.ResetStorage();
        order.mUnits.Insert(&v);
        if (selection==Selected) order.mUnits.Insert(&u);
        if (selection==Foreign) {
            guest.mUnit77C.Set(&u);
            order.mUnits.Insert(&guest);
        }
        if (selection==NoGuard) u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(0);
        match.transportation=selection==Reposition || selection==Stationary;
        if (selection==Stationary) v.mUnitMotion=nullptr;
        order.mVariable.mType=selection==All?UNITCOMMAND_TransportUnloadUnits:
                                             UNITCOMMAND_TransportUnloadSpecificUnits;
        order.mTarget.mEntity.Set(nullptr);order.mTarget.mType=STITARGET_Position;
        order.mTarget.mPosition={goal.x+.5f,0,goal.z+.5f};
        launch=dynamic_cast<CUnitCarrierLaunch*>(Factory{}.CreateTask(&parent,v,order));
        Check(launch && v.HasState(UNITSTATE_TransportUnloading));
    }
    void ObserveLaunch() {
        Show(launch->mUnknown24);Show(launch->mSelected);Show(U(launch->mRemaining.mMembers.size()));
        Show(U(launch->mGoal.layer));Show(U(p->mPickupDelay));Show(U(p->mStored.mMembers.size()));
        TraceFlight();
    }
    CUnitGuardTask* guardTask=nullptr;
    void StartGuard() {
        auto* cmd=cargo.Front();
        Check(cmd && cmd->mVariable.mType==UNITCOMMAND_Guard);
        u.GetAttributes().mCommandCaps=RULEUCC_Guard;
        auto& parent=drive.command[0];
        parent.mResult=AIRESULT_Unknown;
        s.mTaskStage.NewThread(&parent,false);
        guardTask=dynamic_cast<CUnitGuardTask*>(Factory{}.CreateTask(&parent,u,*cmd));
        Check(guardTask && u.HasState(UNITSTATE_Guarding));
    }
    void ObserveGuard() {
        Show(guardTask->mUnknown24);Show(guardTask->mFollow);
        auto& p=guardTask->mPosition;
        Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z));
        auto c=guardTask->mLastCell;
        Show(std::uint16_t(c.x)+65536u*std::uint16_t(c.z));
        Show(u.mNavigator->GetSpeedThroughGoal());
    }
    void StopGuard() {
        auto* thread=drive.command[0].mThread;
        Check(thread && thread->mTaskTop==guardTask && thread->PopTask());
        Check(!u.HasState(UNITSTATE_Guarding));
        guardTask=nullptr;
    }
    void EndLaunch(Selection selection) {
        Check(!v.HasState(UNITSTATE_TransportUnloading));
        Check(Loaded()==(selection==Foreign));
        Show(Loaded());Show(U(p->mUsed));Show(U(cargo.mCommands.size()));
        auto* cmd=cargo.Front();
        Check(bool(cmd)==(selection!=Foreign && selection!=NoGuard));
        if (cmd) {
            auto& k=cmd->mConstant;
            Show(U(k.mId));Show(U(k.mFormationId));
            auto& q=k.mOrientation;
            for (auto x:{q.w,q.x,q.y,q.z,k.mScale}) Show(Bits(x));
            Show(U(cmd->mVariable.mType));Show(U(cmd->mVariable.mTarget.mType));
            auto& point=cmd->mVariable.mTarget.mPosition;
            for (auto x:{point.x,point.y,point.z}) Show(Bits(x));
            Check(cmd->mVariable.mType==UNITCOMMAND_Guard);
            cargo.Clear();
            delete cmd;
        }
        Check(commands.mCommands.empty());
    }
};
} // namespace launch

int main(int argc,char** argv) {
    Moho::CUnitCarrierLaunch empty;
    launch::Check(!empty.mSelected && empty.mRemaining.mMembers.empty());
    launch::Check(empty.mGoal.layer==Moho::LAYER_None && empty.mGoal.area.x0==0 && empty.mGoal.excluded.y1==0);
    return TestRefuel<launch::Sortie>(argc,argv,launch::Run<launch::Sortie>);
}
