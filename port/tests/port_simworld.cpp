#include "simworld_fixture.h"
#include "../src/moho/CommandDecoder.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimulationControl.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/GameRules.h"

namespace simworld {
using namespace Moho;
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native : SimSpawnService,SimControlActions,RRuleGameRules {
    const Input& in;
    Sim sim;
    EntityDB db;
    Entity plain;
    Unit unit;
    Army armies[2];
    RUnitBlueprint bp{"unit",this};
    SimulationCommandSink sink{sim};
    CDecoder decode{sink,{},this};
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    RUnitBlueprint* FindUnit(const RResId& id) override {
        Name(id.mName.c_str());
        return in.lookup?&bp:nullptr;
    }
    Unit* ConstructUnit(const SUnitCreationData& d) override {
        Check(d.mArmy==armies+in.army && d.mBlueprint==&bp);
        Show(1);Raw(&d.mPose,7);Show(d.mFlag24);Show(d.mFlag25);Show(d.mFlag30);
        Show(d.mMode);Show(d.mBuilder!=nullptr);Show(d.mData.State()!=nullptr);
        return &unit;
    }
    void CreateProp(const char* name,const VTransform& pose,float scale,bool a,bool b) override {
        Show(2);Name(name);Raw(&pose,7);Show(floats::Bits(scale));Show(a);Show(b);
    }
    void WarpUnit(Unit& who,const VTransform& pose) override {
        Check(&who==&unit);Show(3);Raw(&pose,7);
    }
    bool HasResearch(U id) override { return id==in.slot && in.live; }
    void Research(const SResearchCommand& cmd,bool clear) override {
        Show(4);Show(cmd.mId.value);Show(cmd.mUnknown04);Show(cmd.mWord8);Show(cmd.mWordC);
        Show(cmd.mType);Show(clear);
    }
    explicit Native(const Input& x):in(x) {
        sim.mRules=this;sim.mSpawn=this;sim.mEntities=&db;
        sim.mConsole.mSender=x.source;sim.mConsole.mCheatsEnabled=x.cheats;
        SIM_Control(sim).actions=this;
        sim.mArmies={armies,armies+1};
        for (auto& army:armies) {
            army.SetIgnoreUnitCap(true);
            army.mVariable.mUnknown160=x.blocked;
            for (U j=0;j<4;++j) if (x.mask&(1u<<j)) army.mVariable.mSetC0.Add(j);
        }
        plain.mArmy=unit.mArmy=armies;
        plain.mSim=unit.mSim=&sim;
        plain.mConstant.mEntity={17};unit.mConstant.mEntity={18};
        Check(db.Index(plain) && db.Index(unit));
    }
    ~Native() { db.Unindex(plain);db.Unindex(unit); }
    void Fire() {
        CMessage message{uint8_t(in.type)};
        message.Append(in.message.data()+3,U(in.message.size()-3));
        Check(decode.Decode(message));
    }
    void Report() {
        Show(plain.mUnknown1A1);Show(unit.mUnknown1A1);
        Show(sim.mDestroyed.size());
        for (auto* e:sim.mDestroyed) Show(e->mConstant.mEntity.value);
        Show(!plain.mDirty.Empty());Show(!unit.mDirty.Empty());
        if (!plain.mDirty.Empty() && in.type==13) {
            Raw(&plain.mVariable.mTransform28,7);Raw(&plain.mVariable.mTransform44,7);
            Show(floats::Bits(plain.mVariable.mUnknown60));
        }
        Show(sim.mConsole.mRequesters.size());
        for (auto sender:sim.mConsole.mRequesters) Show(sender);
        U digest[4];sim.mSync.Final(digest);Raw(digest,4);
    }
};
} // namespace simworld
int main(int argc,char** argv) { return simworld::Run<simworld::Native>(argc,argv); }
