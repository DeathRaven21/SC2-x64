#include "ai_brain_lua.h"
#include "sim_spawn.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace spawntest {
using namespace aibrain64;
struct Native : Host, SimSpawnService {
    Vm game{*this};
    EntityDB db;
    RUnitBlueprint bp[count+1]{{"a",&rules},{"b",&rules},{"c",&rules},{"d",&rules},
                               {"e",&rules},{"f",&rules},{"g",&rules},{"spawn",&rules}};
    Unit units[count];
    const SUnitCreationData* request=nullptr;
    U calls=0;
    Unit* ConstructUnit(const SUnitCreationData& d) override {
        Check(&d==request);
        ++calls;
        return units;
    }
    Native() {
        game.Initialize(init);
        sim.mEntities=&db;
        sim.mSpawn=this;
        game.army.mConstant.mIndex=armyIndex;
        for (U j=0;j<count;++j) {
            auto& unit=units[j];
            unit.mSim=&sim;
            unit.mConstant.mEntity.value=Id(j);
            unit.mConstant.mBlueprint=bp+j;
            Check(db.Index(unit));
        }
    }
    ~Native() { for (auto& unit:units) db.Unindex(unit); }
    void Step(U i,const Input& in) {
        for (U j=0;j<=count;++j) {
            bp[j].mGeneral.mCapCost=Cost(i,j);
            if (j<count) units[j].mUnitVariable.mUnknown20=Skip(i,j) ? (std::uint64_t(1)<<40):0;
        }
        auto& army=game.army;
        army.SetUnitCap(in.cap);
        army.SetIgnoreUnitCap(in.ignore);
        VTransform pose;
        static_assert(sizeof(pose)==sizeof in.pose);
        std::memcpy(&pose,in.pose,sizeof pose);
        Unit* builder=in.builder ? units+1:nullptr;
        SUnitCreationData c(army,bp[count],pose,in.mode,builder,in.flag,
                            in.data ? Global(game.L,"data"):LuaObject{});
        Check(c.mArmy==&army && c.mBlueprint==bp+count && c.mBuilder==builder);
        if (c.mData.State()) {
            Check(c.mData.Push());
            lua_setglobal(game.L,"value");
        }
        request=&c;
        calls=0;
        auto* result=sim.mSpawn->CreateUnit(c,in.notify);
        Check(!result || result==units);
        Run(game.vm,"inspect(value) value=nil");
        float out[7];
        std::memcpy(out,&c.mPose,sizeof out);
        Show(i,army.UnitCap(),army.IgnoreUnitCap(),army.UnitCapUsed(),out,c.mFlag24,c.mFlag25,c.mMode,
             c.mBuilder,c.mFlag30,c.mData.State(),calls,result,Result(game.vm));
        request=nullptr;
        SUnitCreationData fromPoint(army,bp[count],pose.position,in.mode,builder,in.flag,
                                    in.data ? Global(game.L,"data"):LuaObject{});
        Check(fromPoint.mArmy==&army && fromPoint.mBlueprint==bp+count && fromPoint.mBuilder==builder);
        if (fromPoint.mData.State()) {
            Check(fromPoint.mData.Push());
            lua_setglobal(game.L,"value");
        }
        Run(game.vm,"inspect(value) value=nil");
        std::memcpy(out,&fromPoint.mPose,sizeof out);
        Show(i,army.UnitCap(),army.IgnoreUnitCap(),army.UnitCapUsed(),out,fromPoint.mFlag24,
             fromPoint.mFlag25,fromPoint.mMode,fromPoint.mBuilder,fromPoint.mFlag30,
             fromPoint.mData.State(),calls,result,Result(game.vm));
    }
};
} // namespace spawntest

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return spawntest::RunCases<spawntest::Native>(argc,argv);
}
