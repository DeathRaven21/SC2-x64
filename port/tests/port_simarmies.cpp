#include "armycreate_native.h"
#include "simarmies_fixture.h"
#include "../src/moho/SimBoot.h"
#include "../src/moho/SimConsole.h"

namespace simarmies {
void Test(const Batch& d) {
    World w(d);
    auto* L=w.vm.Get();
    std::vector<ArmyLaunchInfo> launch;
    std::vector<LuaObject> setup;
    Require(!w.vm.Run(d.Source(),"@startup"));
    for (U j=0;j<d.count;++j) {
        setup.push_back(w.Global(("setup"+std::to_string(j)).c_str()));
        launch.push_back(Launch(d.mask+j));
    }
    {
        SimBoot owner;
        Sim& sim=owner.State();
        sim.mRules=&w.rules;sim.mMap=&w.map;sim.mLua=L;sim.mRandom=&w.rng;sim.mEntities=&w.db;
        sim.mFocusArmy=d.focusArmy;
        sim.mArmies.resize(d.initial);
        sim.mConsole.mNames={d.Player(0),d.Player(1)};
        for (U j:{0u,1u,255u}) {
            sim.mConsole.mSender=j;
            Name(SIM_CommandSender(sim));
        }
        owner.CreateArmies(launch,setup,w.options);
        Require(sim.mArmies.size()==d.count);
        owner.InitializePrebuiltUnits(w.options);
        Show(lua_gettop(L));
        lua_settop(L,0);
        lua_getglobal(L,"result");
        Name(lua_tostring(L,-1));lua_pop(L,1);
        for (U j=0;j<d.count;++j) {
            auto* a=sim.mArmies[j];
            Require(a && a->mConstant.mIndex==j);
            auto& v=a->mVariable;
            Show(v.mUnknownB8);Show(v.mSetC0.mWords[0]);
            Show(Bits(v.mPoint164.x));Show(Bits(v.mPoint164.y));
            lua_getglobal(L,"brains");lua_rawgeti(L,-1,int(j+1));
            Require(a->GetBrain()->Table().Push() && lua_rawequal(L,-1,-2));
            lua_pop(L,3);
        }
    }
    Require(!CAiBrain::InstanceCount() && !CPlatoon::InstanceCount());
    if (d.count>=2 && d.id<16) {
        // Native rejection after the first army has already created tasks
        // must leave no dangling army slot or live script object.
        SimBoot owner;
        auto& sim=owner.State();
        sim.mRules=&w.rules;sim.mMap=&w.map;sim.mLua=L;sim.mRandom=&w.rng;sim.mEntities=&w.db;
        setup[1]=LuaObject();
        bool rejected=false;
        try { owner.CreateArmies(launch,setup,w.options); }
        catch (const std::invalid_argument&) { rejected=true; }
        Require(rejected && sim.mArmies.empty());
        Require(!CAiBrain::InstanceCount() && !CPlatoon::InstanceCount());
    }
    std::putchar('\n');
}
} // namespace simarmies

int main(int argc,char** argv) {
    using namespace simarmies;
    Register();
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):96;
    for (unsigned i=0;i<n;++i) Test(Batch(i));
}
