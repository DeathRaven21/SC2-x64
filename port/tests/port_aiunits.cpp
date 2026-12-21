#include "ai_brain_lua.h"
#include "aiunits_fixture.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Unit.h"

namespace aiunits {
using namespace aibrain64;
struct Data : Catalog {
    mutable std::string lookups;
    RUnitBlueprint bp[8]{{ids[0],this},{ids[1],this},{ids[2],this},{ids[3],this},
                         {ids[4],this},{ids[5],this},{ids[6],this},{ids[7],this}};
    Data() {
        for (U i=0;i<8;++i) bp[i].mBlueprintOrdinal=int(32+i);
    }
    RBlueprint* AtOrdinal(int ordinal) const override {
        lookups+=std::to_string(ordinal)+",";
        U n=aiunits::Lookup(unsigned(ordinal));
        return n<8 ? const_cast<RUnitBlueprint*>(bp+n) : nullptr;
    }
    RUnitBlueprint* FindUnit(const RResId& key) override {
        lookups+=key.mName+",";
        U n=aiunits::Find(key.mName);
        return n<8 ? bp+n : nullptr;
    }
};

struct Native : Host {
    Data data;
    Vm game{*this};
    EntityDB db;
    Unit units[count];
    CUnitCommand command;
    CUnitCommandQueue queues[count];
    Native() {
        game.Describe("GetNoRushTicks","GetNoRushTicks");
        game.Describe("GetArmyStartPos","GetArmyStartPos");
        game.Describe("FindUnitToUpgrade","FindUnit");
        game.Describe("GetListOfUnits","GetListOfUnits",true);
        game.Initialize(init);
        sim.mRules=&data;
        sim.mEntities=&db;
        game.army.mConstant.mIndex=army;
        game.army.mUnitSets.resize(6);
        game.army.mFirstUnitOrdinal=32;
        game.army.mLastUnitOrdinal=37;
        for (U j=0;j<count;++j) {
            auto& u=units[j];
            u.mSim=&sim;
            u.mConstant.mEntity.value=Id(j);
            u.mConstant.mBlueprint=data.bp+index[j];
            Check(db.Index(u));
            if (j && j+1<count) Check(game.army.mUnitSets[index[j]].Insert(&u).second);
            Check(u.CScriptObject::Attach(Global(game.L,Name(j).c_str())));
        }
        PutCategory(game.L,data,"all",{32,33,34,35,36,37});
        PutCategory(game.L,data,"some",{32,33});
        PutCategory(game.L,data,"empty",{});
        PutCategory(game.L,data,"same",{32,170});
        PutCategory(game.L,data,"extra",{30,35,36,38,170,269});
        U j=1;
        for (const auto& entry:db.ArmyRange(army)) Check(entry.second==units+j++);
        Check(j+1==count);
        Entity limit;
        limit.mConstant.mEntity.value=~0u;
        Check(db.Index(limit));
        auto last=db.ArmyRange(4095),outside=db.ArmyRange(4096);
        Check(last.first!=last.last && last.first->second==&limit && outside.first==outside.last);
        db.Unindex(limit);
        Check(!lua_gettop(game.L));
        // LuaPlus throws its own C++ exception from failed table.insert.
        // Exercise the protected callback boundary on the native VM.
        aibrain64::Run(game.vm,R"lua(
            local saved=table.insert
            table.insert=function() error("insert rejected") end
            local ok,e=pcall(brain.GetListOfUnits,brain,all)
            table.insert=saved
            assert(not ok and string.find(e,"insert rejected",1,true))
            assert(#brain:GetListOfUnits(all)==13)
        )lua");
    }
    ~Native() {
        for (auto& queue:queues) queue.mCommands.clear();
        for (auto& unit:units) db.Unindex(unit);
    }
    void Step(U i) {
        data.lookups.clear();
        game.army.SetStartPosition({X(i),Y(i)});
        game.army.mVariable.mUnknown16C=Ticks(i);
        for (U j=0;j<count;++j) {
            U f=Flags(i,j);
            auto& u=units[j];
            u.mVariable.mUnknown114=(f&1)!=0;
            u.mVariable.mUnknown115=(f&2)!=0;
            u.mUnknown1A1=(f&4)!=0;
            auto& q=queues[j];
            u.mCommandQueue=(f&24) ? &q:nullptr;
            q.mCommands.clear();
            if (f&16) q.mCommands.emplace_back((f&8) ? &command:nullptr);
            Check(u.IsIdle()==((f&24)!=24));
        }
        aibrain64::Run(game.vm,"sample("+std::to_string(i)+")");
        std::printf("%u %s %s\n",i,Result(game.vm).c_str(),data.lookups.c_str());
    }
};
} // namespace aiunits

int main(int argc,char** argv) {
    return aiunits::Run<aiunits::Native>(argc,argv);
}
