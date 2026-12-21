#include "ai_brain_lua.h"
#include "aibrainecon_fixture.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/HeightMap.h"

namespace aibrainecon {
using namespace aibrain64;
static SEconValue Econ(Value v) { return {v.v[0],v.v[1],v.v[2]}; }

struct Native : Host {
    Vm game{*this};
    CEconomy economy{&sim,1,Econ(initial)};
    HeightMap heights{width-1,height-1};
    STIMap terrain{heights};
    Native() {
        game.Describe("GetMapWaterRatio","GetEconomyStored");
        game.Describe("SetMaxStorage","GiveResource",true);
        game.Initialize(setup);
        game.army.economy=&economy;
        sim.mMap=&terrain;
        for (U i=0;i<width*height;++i) heights.Data()[i]=(i*2701u)&0xffff;

        CEconomy empty;
        Check(!empty.mSim && empty.mArmyIndex==~0u && !empty.mStorage && empty.mSharing);
        Check(empty.mRequests.Empty());
        empty.mRequests.Unlink();
        auto& n=economy.mTotals.mTotals;
        {
            CEconStorage extra(economy,Econ(initial));
            Check(n[0]==1000000127 && n[1]==1000000254 && n[2]==1000000045);
        }
        Check(n[0]==1000000000 && n[1]==1000000000 && n[2]==1000000000);
        // The original enum parser accepts numbers beyond the array. The
        // port must reject these without overwriting another economy field.
        aibrain64::Run(game.vm,R"lua(
            assert(not pcall(brain.SetMaxStorage,brain,"3",99))
            assert(not pcall(brain.GiveResource,brain,"-1",99))
            assert(not pcall(brain.GetEconomyIncome,brain,"BAD"))
        )lua");
    }
    void Prepare(U i,const Value* values) {
        auto& v=economy.mTotals.mValues;
        v[1]=Econ(values[0]);
        v[3]=Econ(values[1]);
        v[4]=Econ(values[2]);
        terrain.SetWater(i%8!=0,float(i%513));
    }
    void Execute(const std::string& code,bool missing) {
        game.army.economy=missing ? nullptr : &economy;
        aibrain64::Run(game.vm,code);
        game.army.economy=&economy;
    }
    U Read(const char* name) const {
        lua_getglobal(game.L,name);
        Check(lua_type(game.L,-1)==LUA_TNUMBER);
        U result=Bits(lua_tonumber(game.L,-1));
        lua_pop(game.L,1);
        return result;
    }
    void Storage(Value v) { economy.SetStorage(Econ(v)); }
    void Refund(Value v,bool built) { economy.Refund(Econ(v),built); }
    void Extra(U i,Value v,U n) {
        economy.Give(Econ(v),i&1);
        economy.AddValue50(Econ(v));
        economy.SetMaxStorage(EEconResource(i%3),(uint64_t(~n)<<32)|n);
    }
    Value Take(Value v) {
        auto out=economy.Take(Econ(v));
        return {{out[0],out[1],out[2]}};
    }
    void Save() {
        auto print=[](SEconValue value) { for (int i=0;i<3;++i) Print(value[i]); };
        print(economy.mGiven);
        print(economy.mRecorded);
        for (auto n:economy.mTotals.mTotals) { Print(U(n)); Print(U(n>>32)); }
        for (auto v:economy.mTotals.mValues) print(v);
        print(economy.mStorage->Get());
        Print(U(economy.mSharing));
        for (auto key:stats) {
            auto* item=game.army.stats.GetItem(key,false);
            Print(item ? U(item->mType.load()) : 0u);
            Print(item ? U(item->mValue.load()) : 0u);
        }
        std::puts("");
    }
};
} // namespace aibrainecon
int main(int argc,char** argv) {
    return aibrainecon::Run<aibrainecon::Native>(argc,argv);
}
