#include "../src/moho/SimChecksum.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/EntityBlueprint.h"
#include "../src/moho/Entity.h"
#include "simchecksum_fixture.h"

namespace checksum {
using namespace Moho;
struct Army final : SimArmy {
    Sim* sim=nullptr;
    CEconomy economy;
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
    CEconomy* GetEconomy() override { return &economy; }
};
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Blueprint final : REntityBlueprint {
    using REntityBlueprint::REntityBlueprint;
    gpg::RType* GetClass() const override { return nullptr; }
    gpg::RRef GetDerivedObjectRef() override { return {this,nullptr}; }
};
struct Object final : Entity {
    U index=0;
    gpg::Vector3 GetVelocity() const override {
        gpg::Vector3 v;
        Velocity(&v,index);
        return v;
    }
};
void Test() {
    Sim sim;
    sim.mBeat=Beat();
    Army armies[3];
    for (U i=0;i<Armies();++i) {
        auto& a=armies[i];
        sim.mArmies.push_back(&a);
        a.sim=&sim;
        a.mConstant.mArmyName=ArmyName(i);
        a.mConstant.mPlayerName=Label(i);
        Totals(&a.economy.mTotals,i);
        for (U j=Research(i);j>0;--j) a.mResearch[j*2].mFlags=Flags(i,j-1);
    }
    Spec spec;
    std::unique_ptr<Blueprint> blueprints[4];
    Object entities[4];
    for (U i=0;i<Entities();++i) {
        auto& e=entities[i];
        e.index=i;
        e.mConstant.mEntity.value=Id(i);
        if (auto* id=BlueprintName(i)) {
            blueprints[i]=std::make_unique<Blueprint>(id,&spec);
            e.mConstant.mBlueprint=blueprints[i].get();
        }
        e.mVariable.mUnknown1C[0]=Health(i);
        Pose(&e.mVariable.mTransform28,i);
        e.mDirty.MoveToTailOf(&sim.mDirty);
    }
    CRandomStream random;
    Random(&random); sim.mRandom=&random;
    if (Trace()) {
        sim.mLogFile=std::fopen("simchecksum64.tmp","w+b");
        Require(sim.mLogFile!=nullptr);
    }
    SIM_UpdateChecksum(sim);
    if (trial%3) {
        auto value=static_cast<unsigned char>(trial);
        sim.mSync.Update(&value,1);
    }
    std::string log;
    if (auto* f=sim.mLogFile) {
        auto n=std::ftell(f);
        Require(n>0 && n<65536);
        log.resize(n);
        std::rewind(f);
        Require(std::fread(log.data(),1,n,f)==std::size_t(n));
        std::fclose(f);
        sim.mLogFile=nullptr;
        std::remove("simchecksum64.tmp");
    }
    Show(&sim.mSync,log);
}
} // namespace checksum

int main(int argc,char** argv) {
    using namespace checksum;
    for (;trial<U(argc>1?std::atoi(argv[1]):320);++trial) Test();
}
