#include "../src/moho/IssueImmediate.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandList.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "immediate_fixture.h"
extern "C" {
#include "lua.h"
}

namespace immediate {
using namespace Moho;
struct Report final : IAiCommandILDispatch {
    U index=0;
    CommandUnits* change=nullptr;
    void Wake() override {
        Show(index+0x70);
        if (change) change->mMembers.ResetStorage();
    }
    void DetachAll() override { std::abort(); }
};
struct Native {
    ScriptState vm;
    Sim sim;
    Unit actors[limit];
    CUnitCommandIL queues[limit];
    Report wakes[limit];
    CommandUnits members;
    CCommandDB db{&sim};
    SUnitCommand order;
    U round;
    Native(U n,FILE* log) : round(n) {
        CScriptObject::Register(vm.Get());
        sim.mLogFile=log;
        sim.mLua=vm.Get();
        sim.mCommandManager=&db;
        sim.mCommandSequence=n;
    }
    void Order(U n) {
        U values[32];
        for (U i=0;i<32;++i) values[i]=Sample(n,i);
        order.mId=int(values[0]); order.mUnknown04=int(values[1]); order.mUnknown08=int(values[2]);
        order.mType=EUnitCommandType(values[3]);
        std::memcpy(&order.mTarget,values+4,20);
        std::memcpy(&order.mSecondaryTarget,values+9,20);
        order.mFormationId=int(values[14]);
        std::memcpy(&order.mOrientation,values+15,16);
        std::memcpy(&order.mScale,values+19,4);
        order.mUnknown70=int(values[28]);
        order.mUnknown74=int(values[29]);
        std::memcpy(&order.mUnknown78,values+30,4);
        std::memcpy(&order.mUnknown7C,values+31,4);
        if (n%2) {
            Check(!vm.Run("payload={false,3,'abc'}","@fixture"));
            lua_getglobal(vm.Get(),"payload");
            order.mData=LuaObject(vm.Get(),-1);
            lua_pop(vm.Get(),1);
        }
        order.mCells.resize(n%8,{});
        for (U i=0;i<n%8;++i) {
            U x=Cell(n,i); std::memcpy(&order.mCells[i],&x,4);
        }
        auto copy=order;
        Show(copy.mId);Show(copy.mUnknown04);Show(copy.mUnknown08);Show(copy.mType);
        std::memcpy(values+4,&copy.mTarget,20);
        std::memcpy(values+9,&copy.mSecondaryTarget,20);
        values[14]=copy.mFormationId;
        std::memcpy(values+15,&copy.mOrientation,16);
        for (U i=4;i<19;++i) Show(values[i]);
        Show(Bits(copy.mScale));
        Show(copy.mUnknown70);Show(copy.mUnknown74);Show(Bits(copy.mUnknown78));Show(Bits(copy.mUnknown7C));
        Check(copy.mCells.begin()!=order.mCells.begin() && copy.mCells.size()==n%8);
        for (auto cell:copy.mCells) { U value; std::memcpy(&value,&cell,4); Show(value); }
        Show(copy.mData.State()!=nullptr);
    }
    void Add(U i,U id,U slots,bool missing,bool dead,bool destroyed) {
        auto& actor=actors[i];
        actor.mConstant.mEntity.value=id;
        actor.mSim=&sim;
        actor.mVariable.mUnknown115=dead;
        actor.mUnknown1A1=destroyed;
        actor.mUnitVariable.mFlags68[5]=true;
        queues[i].mUnit=&actor;
        if (!missing) actor.mCommandIL=queues+i;
        for (U j=0;j<slots;++j) queues[i].Append(nullptr);
        actor.mDispatchIL=wakes+i;
        wakes[i].index=i;
        if (round%3==0) wakes[i].change=&members;
        members.Insert(&actor);
    }
    void Issue() {
        auto* c=UNIT_IssueImmediateCommand(sim,order,members);
        Show(c!=nullptr); Show(U(db.mCommands.size())); Show(sim.mCommandSequence);
        for (auto& q:queues) {
            Show(U(q.mCommands.size()));
            Show(!q.mCommands.empty() && c && q.mCommands.back().Get()==c);
        }
        if (c) {
            Show(c->mConstant.mId);Show(c->mVariable.mType);
            for (auto* entity:c->mUnits.mMembers) Show(entity->mConstant.mEntity.value);
            for (auto cell:c->mVariable.mCells) { U x;std::memcpy(&x,&cell,4);Show(x); }
            delete c;
        }
        Check(db.mCommands.empty());
        for (int id:db.mRemoved) Show(id);
        U digest[4]{};
        sim.mSync.Final(digest);
        for (auto x:digest) Show(x);
    }
};
} // namespace immediate

int main(int argc,char** argv) {
    return immediate::Cases<immediate::Native>(argc>1?std::atoi(argv[1]):256,"immediate64.tmp");
}
