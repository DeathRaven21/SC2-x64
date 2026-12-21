#include "simload_native.h"
#include "simcargo_fixture.h"
#include "../src/moho/CommandUnloadUnits.h"

namespace simcargo {
using namespace Moho;
struct Client : World {
    using World::World;
    void Unload(Selection selection,Cell goal) {
        auto& parent=drive.command[1];
        parent.mResult=AIRESULT_Unknown;
        s.mTaskStage.NewThread(&parent,false);
        order.mUnits.mMembers.ResetStorage();
        order.mUnits.Insert(&v);
        if (selection==ThisUnit) order.mUnits.Insert(&u);
        if (selection==OtherCarrier) {
            auto& guest=drive.game.u[2];
            guest.mUnit77C.Set(&u);
            order.mUnits.Insert(&guest);
        }
        if (selection==Blocked) u.mUnitVariable.mPathMove=PMT_Invalid;
        if (selection==Reposition) BuildOccupancy::Fill(drive.ground,{1,1,14,32},true);
        if (selection==Fixed) v.mUnitMotion=nullptr;
        order.mVariable.mType=selection==All?UNITCOMMAND_TransportUnloadUnits:
                                              UNITCOMMAND_TransportUnloadSpecificUnits;
        order.mTarget.mEntity.Set(nullptr);order.mTarget.mType=STITARGET_Position;
        order.mTarget.mPosition={goal.x+.5f,0,goal.z+.5f};
        if (selection==Linked) {
            auto* task=new CUnitUnloadUnits(parent,NavigationGoal(SOCellPos{goal.x,goal.z}),order.mUnits,&order);
            Check(task->mCommand.Get()==&order);
        } else Check(Factory{}.CreateTask(&parent,v,order)!=nullptr);
    }
};
} // namespace simcargo
int main(int argc,char** argv) {
    Moho::UNIT_RegisterBlueprintReflection();gpg::SER_RunHelpers();
    Moho::CUnitUnloadUnits blank;
    Moho::NavigationGoal goal{};
    simcargo::Check(!std::memcmp(&blank.mGoal,&goal,sizeof(goal)) && !blank.mRestricted &&
                    !blank.mCommand.Get() && blank.mSelected.mMembers.empty() && blank.mRequested.mMembers.empty());
    return simcargo::Run<simcargo::Client>(argc,argv);
}
