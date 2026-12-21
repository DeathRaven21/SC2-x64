#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "aiorders_fixture.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDB.h"
#include <windows.h>

namespace aiorders {
using namespace aibrain64;
struct Rules : Catalog {
    EntityCategory factory,empty;
    Rules() { factory.mSet.Add(32); }
    const EntityCategory& LookupCategory(const char* name) const override {
        return std::strcmp(name,"FACTORY") ? empty:factory;
    }
};
struct Native : Host,IAiCommandDispatch {
    Rules catalog;
    Vm game{*this};
    buildcheck::World world;
    RUnitBlueprint target{"test",&catalog},producer{"builder",&catalog};
    EntityDB entities;
    CCommandDB db{&sim};
    Unit unit;
    CAiBuilderImpl builder;
    CUnitCommandQueue primary{&unit},alternate{&unit};
    U wakes=0;
    void Wake() override { ++wakes; }
    Native() {
        game.Describe("BuildUnit","BuildUnit");
        game.Describe("BuildStructure","BuildStructure",true);
        game.Initialize(init);
        sim.mRules=&catalog;
        sim.mLua=game.L;
        sim.mEntities=&entities;
        sim.mCommandManager=&db;
        game.army.mConstant.mIndex=2;
        game.army.SetStartPosition({5,6});
        target.mBlueprintOrdinal=33;
        producer.mBlueprintOrdinal=32;
        Check(unit.CScriptObject::Attach(Global(game.L,"builder")));
        unit.mConstant.mEntity.value=1;
        unit.mConstant.mBlueprint=&producer;
        unit.mArmy=&game.army;
        unit.mSim=&sim;
        unit.mDispatch=unit.mAlternateDispatch=this;
        unit.mCommandQueue=&primary;
        unit.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(-1);
        Check(entities.Index(unit));
    }
    ~Native() { entities.Unindex(unit); }
    void Command(const CUnitCommand& command) {
        auto& c=command.mConstant;
        auto& v=command.mVariable;
        Show(c.mId);Show(v.mType);Show(c.mBlueprint==&target);
        for (float x:{c.mOrientation.w,c.mOrientation.x,c.mOrientation.y,c.mOrientation.z})
            Show(placement::Bits(x));
        for (auto* p:{&v.mTarget,&v.mSecondaryTarget}) {
            Show(p->mType);
            Show(p->mEntity.value);
            placement::Point(p->mPosition);
        }
        Show(U(v.mCells.size()));
        for (auto cell:v.mCells) Show(U(std::uint16_t(cell.x))|(U(std::uint16_t(cell.z))<<16));
    }
    void Step(const Data& q) {
        world.Begin(sim,target,q);
        catalog.reply=q.found?&target:nullptr;
        catalog.finds=0;
        game.army.mVariable.mUnknown10C=q.full;
        unit.mBuilder=q.builder ? &builder:nullptr;
        unit.mVariable.mUnknown115=q.dead;
        unit.mAlternateQueue=q.alternate ? &alternate:nullptr;
        producer.mBuild.mBuildSingle=q.single;
        wakes=0;
        Run(game.vm,q.script);
        auto& brain=game.self;
        Show(brain.BuildUnit(unit,q.found ? &target:nullptr,0));
        Show(brain.BuildUnit(unit,"direct",int(q.trial%3)-1));
        auto& sites=brain.mBuildSites;
        Row(q.trial,Result(game.vm),catalog.finds,catalog.lookup,U(primary.mCommands.size()),
            U(alternate.mCommands.size()),wakes,U(sites.size()),U(db.mCommands.size()));
        for (const auto& item:sites) {
            Show(item.first.x);Show(item.first.y);Show(item.second.mUnit.Get()==&unit);
            Show(item.second.mCommand.Get()!=nullptr);
        }
        sites.clear();
        for (auto* queue:{&primary,&alternate}) {
            for (auto& ref:queue->mCommands) Command(*ref.Get());
            queue->Clear();
        }
        while (!db.mCommands.empty()) delete db.mCommands.begin()->second;
    }
};
} // namespace aiorders
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aiorders::Cases<aiorders::Native>(argc>1?std::atoi(argv[1]):512);
}
