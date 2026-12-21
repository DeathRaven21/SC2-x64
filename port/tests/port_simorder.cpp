#include "simdrive_native.h"
#include "simorder_fixture.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace simorder {
using namespace Moho;
struct Recorder : gpg::Stream {
    bool VirtWrite(const char* data,unsigned n) override { Replay(data,n);return true; }
    bool VirtFlush() override { return true; }
};
struct ClientWorld {
    ScriptState vm;
    lua_State* L=vm.Get();
    simdrive::Driver drive;
    Sim& sim=drive.game.sim;
    Unit& unit=drive.game.u[0];
    CCommandDB db{&sim};
    CommandTaskFactory factory;
    CUnitCommandQueue q{&unit};
    std::unique_ptr<IAiCommandDispatchImpl> normal;
    CClientManagerImpl clients{1,3,false};
    CMarshaller send{clients};
    CDecoder decoder{drive.game.receiver,std::make_unique<Recorder>(),nullptr,L};
    ClientWorld(const simbeat::Trial& t,const Map& map,U sender,Mode mode) : drive(t,map) {
        CScriptObject::Register(L);
        Check(!vm.Run(script,"@simorder"));
        lua_getglobal(L,"actor");Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        sim.mLua=L;sim.mCommandTasks=&factory;sim.mCommandManager=&db;
        sim.mConsole.mSender=sender;sim.mConsole.mNames.resize(9);
        clients.AddLocal("local",0,42,sender);
        clients.Register(0,31,decoder);
        send.SetCommandSource(sender);
        drive.Begin(0,map.start[0],map.goal[0],false);
        unit.mArmy->mVariable.mSetC0.Add(sender);
        unit.mCommandQueue=&q;
        unit.mArmy->mVariable.mUnknown160=mode==Unauthorized;
        unit.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(mode==NoMove ? RULEUCC_Stop:3);
        normal=std::make_unique<IAiCommandDispatchImpl>(unit);
        unit.mDispatch=normal.get();
    }
    void Order(U id,Cell goal,bool clear,bool stop=false) {
        BVIntSet selected;
        selected.Add(unitId);
        auto* existing=db.Find(int(id));
        SUnitCommand order(stop ? UNITCOMMAND_Stop:UNITCOMMAND_Move);
        order.mId=int(id);
        if (!stop) order.mTarget={STITARGET_Position,{0xf0000000u},{goal.x+.5f,0,goal.z+.5f}};
        send.IssueCommand(selected,order,clear,false);
        Check(db.Find(int(id))==existing);
    }
    void Edit(U id,Cell goal,bool cancel) {
        if (cancel) send.RemoveUnitFromCommand(int(id),{unitId});
        else send.SetCommandTarget(int(id),{STITARGET_Position,{0xf0000000u},{goal.x+.5f,0,goal.z+.5f}});
    }
    bool Tick(U frame,U id) {
        send.Advance(1);
        clients.DispatchBeat(frame);
        std::putchar('/');
        auto* cmd=db.Find(int(id));
        Show(U(sim.mTick));Show(U(db.mCommands.size()));Show(U(q.mCommands.size()));
        Show(normal->mThread->mWaiting);Show(normal->mIssued);Show(normal->mIdle);
        Show(normal->mResult);Show(q.mType);Show(q.mLastType);
        Show(cmd && !cmd->mUnits.mMembers.empty());
        drive.Record(0);
        return !q.mCommands.empty();
    }
    void Finish(U id) {
        normal.reset();unit.mDispatch=nullptr;
        Check(q.mCommands.empty());
        for (U j=0;j<4;++j) if (auto* cmd=db.Find(int(id+j))) {
            Check(cmd->mUnits.mMembers.empty());
            delete cmd;
        }
        Check(db.mCommands.empty());
        U digest[4];sim.mSync.Final(digest);
        for (auto x:digest) Show(x);
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");std::printf(" %s",lua_tostring(L,-1));lua_pop(L,1);
    }
};
} // namespace simorder

int main(int argc,char** argv) {
    Moho::UNIT_RegisterBlueprintReflection();gpg::SER_RunHelpers();
    return simorder::Run<simorder::ClientWorld>(argc,argv);
}
