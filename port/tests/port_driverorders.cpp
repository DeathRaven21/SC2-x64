#include "driverorders_fixture.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimDriver.h"
#include "../src/moho/UnitCommand.h"
extern "C" {
#include "lua.h"
}

namespace driverorders {
using namespace Moho;
struct Native final : IMessageReceiver {
    CClientManagerImpl clients{1,1,false};
    CMarshaller send{clients};
    static inline std::int64_t now=0;
    CSimDriver driver{send,[]{ return now; }};
    ScriptState source;
    Native() {
        clients.AddLocal("local",0,42,0);
        clients.Register(0,31,*this);
        driver.mSignal=[] { ++signals; };
    }
    void Receive(CMessage& message,CMessageDispatcher&) override {
        clients::Packet(message.Data(),message.Size());
    }
    void Submit(const Sample& x) {
        now=x.now;
        driver.mBeat=x.beat;
        driver.mEpoch=x.epoch;
        driver.mPendingSince=x.pending;
        auto* L=source.Get();
        Check(!source.Run(x.script,"@command"));
        lua_getglobal(L,"v");
        LuaObject data(L,-1);
        lua_pop(L,1);
        BVIntSet ids;
        ids.Add(x.unit);
        if (x.immediate) ids.Add(x.unit+5);
        RResId blueprint;
        blueprint.mName=x.name;
        VTransform pose;
        std::memcpy(&pose,x.pose,28);
        auto& point=pose.position;
        SCoordsVec2 where{point.x,point.z};
        SUnitCommand order(UNITCOMMAND_Move);
        order.mId=int(x.id);
        order.mTarget={STITARGET_Position,{0xf0000000},point};
        SResearchCommand research(2,3);
        research.mId.value=x.id;
        research.mType=EResearchCommandType(1);
        SArmyCommand army{EArmyCommandType(1),0,0,data};
        gpg::fastvector_n<SOCellPos,2> cells;
        cells.resize(x.count,{});
        if (x.count) std::memcpy(cells.begin(),x.cells,x.count*4);
        U result=~0u;
        switch (x.kind) {
        case 0: result=driver.Pause();break;
        case 1: result=driver.Resume();break;
        case 2: result=driver.QuitGame();break;
        case 3: result=driver.StopRecording();break;
        case 4: result=driver.RequestBet();break;
        case 5: result=driver.RespondToBet(x.clear);break;
        case 6: result=driver.SingleStep();break;
        case 7: result=driver.CreateUnit(0,blueprint,where,x.pose[5]);break;
        case 8: result=driver.CreateProp(x.name,point);break;
        case 9: result=driver.DestroyEntity({x.unit});break;
        case 10: result=driver.WarpEntity({x.unit},pose);break;
        case 11: result=driver.UnitCommand({x.unit},x.name,x.value);break;
        case 12: result=driver.IssueCommand(ids,order,x.clear,x.immediate);break;
        case 13: result=driver.IssueMobileFactoryCommand(ids,order,x.clear);break;
        case 14: result=driver.IssueFactoryCommand(ids,order,x.clear);break;
        case 15: result=driver.IssueResearchCommand(research,x.clear);break;
        case 16: result=driver.IssueArmyCommand(army);break;
        case 17: result=driver.IncreaseCommandCount(int(x.id),int(x.amount));break;
        case 18: result=driver.DecreaseCommandCount(int(x.id),int(x.amount));break;
        case 19: result=driver.SetCommandTarget(int(x.id),order.mTarget);break;
        case 20: result=driver.SetCommandType(int(x.id),order.mType);break;
        case 21: result=driver.SetCommandCells(int(x.id),cells,point);break;
        case 22: result=driver.RemoveUnitFromCommand(int(x.id),{x.unit});break;
        case 23: result=driver.ExecuteLua(x.name,data);break;
        case 24: result=driver.SimCallback(x.name,data,ids);break;
        }
        send.Advance(1);
        clients.DispatchBeat(x.index+1);
        Status(x,result,driver.mPendingSince);
        Check(!lua_gettop(L));
    }
};
} // namespace driverorders
int main(int argc,char** argv) {
    return driverorders::Run<driverorders::Native>(argc,argv);
}
