#include "ability_order_fixture.h"
#include "ability_runtime.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/CommandDecoder.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UnitBlueprint.h"
extern "C" {
#include <lua.h>
}

namespace abilityorder {
using namespace Moho;
struct Army final : SimArmy {
    Sim* sim=nullptr;
    CEconomy economy;
    Sim* GetSim() const override { return sim; }
    CEconomy* GetEconomy() override { return &economy; }
    CArmyStats* GetStats() override { std::abort(); }
    CAiBrain* GetBrain() const override { std::abort(); }
};
struct Recorder : gpg::Stream {
    bool VirtWrite(const char* data,unsigned n) override { Record(data,n);return true; }
    bool VirtFlush() override { return true; }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    Army army;
    EntityDB entities;
    CCommandDB db{&sim};
    CommandTaskFactory factory;
    SimulationCommandSink sink{sim};
    modifiers::Catalog spec;
    RAbilityBlueprint bp{"base",&spec};
    Unit unit{&sim};
    CUnitCommandQueue q{&unit};
    CUnitCommandIL immediate{&unit};
    std::unique_ptr<IAiCommandDispatchImpl> normal;
    std::unique_ptr<IAiCommandILDispatchImpl> il;
    CUnitCommand* cmd=nullptr;
    CClientManagerImpl clients{1,3,false};
    CMarshaller send{clients};
    CDecoder decoder{sink,std::make_unique<Recorder>(),nullptr,L};
    explicit Native(const Input& t) {
        CScriptObject::Register(L);
        Check(!vm.Run(script,"@abilityorder"));
        lua_getglobal(L,"actor");Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        sim.mLua=L;sim.mCommandTasks=&factory;sim.mCommandManager=&db;sim.mEntities=&entities;
        sim.mConsole.mSender=t.sender;sim.mConsole.mNames.resize(9);
        sink.mAdvance=[](Sim&,U delta){ Check(delta==1); };
        clients.AddLocal("local",0,42,t.sender);
        clients.Register(0,31,decoder);
        if (t.wire) send.SetCommandSource(t.sender);
        army.sim=&sim;army.mVariable.mSetC0.Add(t.sender);army.mVariable.mUnknown160=!t.authorized;
        unit.mArmy=&army;unit.mConstant.mEntity={unitId};Check(entities.Index(unit));
        unit.mCommandQueue=&q;unit.mCommandIL=&immediate;
        unit.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(t.allow?0x4000000:0);
        unit.mUnitVariable.mAbilities.resize(1);
        auto& info=unit.mUnitVariable.mAbilities[0];
        info.mName="slot";info.mBlueprint=&bp;info.mEnabled=t.enabled;
        bp.mResourceId.mName="alpha";
        bp.mRunScript="Launch";bp.mScriptModule=t.module?"mod.lua":"";
        bp.mDuration=t.duration;bp.mCooldown=t.cooldown;bp.mCooldownOnDeactivation=t.coolAfter;
        bp.mRemoveBuffsOnDeactivate=false;
        bp.mRefreshUIOnActivate=bp.mRefreshUIOnDeactivate=true;
        normal=std::make_unique<IAiCommandDispatchImpl>(unit);
        il=std::make_unique<IAiCommandILDispatchImpl>(unit);
        unit.mDispatch=normal.get();unit.mDispatchIL=il.get();
    }
    void Order(const Input& t) {
        BVIntSet selected;
        selected.Add(unitId);
        SUnitCommand order(UNITCOMMAND_Ability);
        order.mId=int(t.id);
        lua_getglobal(L,keys[t.key]);order.mData=LuaObject(L,-1);lua_pop(L,1);
        if (t.wire) send.IssueCommand(selected,order,t.clear,t.immediate);
        else sink.IssueCommand(selected,order,t.clear,t.immediate);
    }
    void Deliver(const Input& t) {
        if (t.wire) {
            Check(db.mCommands.empty());
            send.Advance(1);
            clients.DispatchBeat(1);
        }
        cmd=db.Find(int(t.id));
    }
    void Tick(U tick) {
        sim.mTick=int(tick);sim.mTaskStage.Tick();Trace();
    }
    void Trace() {
        auto& info=unit.mUnitVariable.mAbilities[0];
        Show(U(db.mCommands.size()));Show(U(q.mCommands.size()));Show(U(immediate.mCommands.size()));
        Show(normal->mThread->mWaiting);Show(il->mThread->mWaiting);
        Show(normal->mIssued);Show(U(il->mTasks.size()));Show(cmd && !cmd->mUnits.mMembers.empty());
        Show(info.mActivationTick);Show(info.mCooldownTick);Show(info.mState);Show(info.mActivated);
        Show(unit.mVariable.mUnknown116);
    }
    void Finish(const Input&) {
        normal.reset();il.reset();unit.mDispatch=nullptr;unit.mDispatchIL=nullptr;
        sim.mTaskStage.DestroyThreads();
        Check(q.mCommands.empty() && immediate.mCommands.empty());
        if (cmd) {
            Check(cmd->mUnits.mMembers.empty());
            delete cmd;
        }
        Check(db.mCommands.empty());
        U digest[4];sim.mSync.Final(digest);
        for (auto x:digest) Show(x);
        lua_getglobal(L,"result");std::printf(" %s",lua_tostring(L,-1));lua_settop(L,0);
    }
};
} // namespace abilityorder

int main(int argc,char** argv) {
    Moho::UNIT_RegisterBlueprintReflection();gpg::SER_RunHelpers();
    return abilityorder::Cases<abilityorder::Native>(argc,argv);
}
