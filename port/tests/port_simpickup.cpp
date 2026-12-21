#include "simdrive_native.h"
#include "simpickup_fixture.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/CommandCallTransport.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace simpickup {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory empty;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char*) const override { return empty; }
};
struct World {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    simdrive::Driver drive;
    Sim& s=drive.game.sim;
    Unit& u=drive.game.u[0];
    Unit& v=drive.game.u[1];
    CUnitCommandQueue cargo{&u},carrier{&v};
    std::unique_ptr<CAiTransportImpl> p;
    World(const simbeat::Trial& trial,const Map& map,Cell goal,Mode mode,float range):drive(trial,map) {
        CScriptObject::Register(L);Check(!vm.Run(script,"@pickup"));
        for (auto* a:{&u,&v}) {
            lua_getglobal(L,a==&u?"passenger":"carrier");
            Check(a->CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        }
        s.mRules=&rules;s.mLua=L;
        u.mCommandQueue=&cargo;v.mCommandQueue=&carrier;
        auto* cells=drive.manager.Paths().CreateRegions(PMT_Land_Small_Water_Surface,w,h);
        std::memset(cells,1,w*h);
        if (mode==Split) cells[goal.z*w+goal.x]=2;
        drive.Begin(0,map.start[0],goal,false);
        Check(drive.terrain.SetPlayableArea({0,0,w,h}));
        v.mConstant.mBlueprint=&drive.bp;v.mArmy=u.mArmy;v.mVariable.mLayer=LAYER_Land;
        drive.bp.mTransport.mStorageRange=range;drive.bp.mTransport.mStorageSize=3;
        Place(goal);Loading(mode!=Inactive);
        if (mode==Ferry) u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_WaitForFerry;
        p=std::make_unique<CAiTransportImpl>(v);v.mTransport=p.get();
        p->mPending.Insert(&u);
        if (mode!=Delayed) Activate();
        auto& parent=drive.command[0];
        parent.mUnit=&u;parent.mSim=&s;
        s.mTaskStage.NewThread(&parent,false);
        Check(CreateCallTransport(parent,&v)!=nullptr);
    }
    void Place(Cell point) { v.mVariable.mTransform28.position={point.x+.5f,0,point.z+.5f}; }
    void Activate() { p->ActivatePending(); }
    void Loading(bool value) { v.mUnitVariable.mUnknown20=std::int64_t(value)<<UNITSTATE_TransportLoading; }
    bool Tick(U frame) {
        drive.Advance(1);std::putchar('/');
        bool running=drive.command[0].mThread!=nullptr;
        if (frame%8==0 || !running) drive.Record(0);
        Show(u.mUnitVariable.mUnknown20);Show(Bits(u.GetPosition().x));Show(Bits(u.GetPosition().z));
        Show(p->mUsed);Show(u.mUnit77C.Get()==&v);Show(p->mPendingActive);Show(u.mParent.Get()==&v);
        std::putchar('\n');return running;
    }
    void End() {
        Check(!lua_gettop(L));lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));lua_settop(L,0);
        u.mVariable.mUnknown115=true;v.mTransport=nullptr;p.reset();
    }
};
} // namespace simpickup
int main(int argc,char** argv) { return simpickup::Run<simpickup::World>(argc,argv); }
