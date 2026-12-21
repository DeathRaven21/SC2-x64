#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "ainear_fixture.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/PathObstacles.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/StructureObstacle.h"
#include <windows.h>

namespace aineartest {
using namespace aibrain64;
struct Native : Host,SimSpawnService {
    buildcheck::World world;
    RUnitBlueprint target{"unit",&rules};
    Vm game{*this};
    Unit created,producer;
    EntityDB db;
    CUnitMotion movement{producer};
    CUnitCommand commands[count];
    CAiBuilderImpl builder;
    Input* active=nullptr;
    Output out;
    const CommandLine& Arguments() const override { return active->noMass ? world.args:args; }
    Unit* ConstructUnit(const SUnitCreationData& c) override {
        Check(c.mArmy==&game.army && c.mBlueprint==&target && !c.mBuilder && !c.mData.State());
        Check(c.mFlag24 && !c.mFlag25 && c.mMode==0 && c.mFlag30);
        out.Save(*active,U(world.paths.obstacles->Count()),&c.mPose);
        return &created;
    }
    Native() {
        game.Describe("CreateUnitNearSpot","CreateUnitNearSpot",true);
        game.Initialize(init);
        sim.mSpawn=this;
        sim.mEntities=&db;
        rules.reply=&target;
        game.army.mConstant.mIndex=2;
        Check(created.CScriptObject::Attach(Global(game.L,"created")));
        producer.mSim=&sim;
        producer.mConstant.mEntity.value=1;
        producer.mBuilder=&builder;
        Check(db.Index(producer));
        for (auto& c:commands) builder.Commands().emplace_back(&c);
    }
    ~Native() {
        db.Unindex(producer);
        builder.Commands().clear();
    }
    void Step(U i,Input& q) {
        out={};
        active=&q;
        game.army.SetIgnoreUnitCap(q.ignore);
        game.army.SetStartPosition({q.start[0],q.start[1]});
        world.Begin(sim,target,q);
        target.mNavigation.mCostStamp=q.stamp;
        PathObstacles stamps({{16,16,q.map[0]},{16,16,q.map[1]}});
        PathGrid first{16,16,{},q.map[0]},second{16,16,{},q.map[1]};
        world.paths.costs={&first,&second};
        world.paths.obstacles=&stamps;
        producer.mUnitMotion=q.motion ? &movement:nullptr;
        producer.mVariable.mTransform28.position=q.from;
        for (U j=0;j<count;++j) {
            commands[j].mTarget=SCommandTarget(q.targets[j]);
            commands[j].mDirty=false;
        }
        Run(game.vm,q.sample);
        out.Show(i,Result(game.vm),world.view.dirty);
        Check(!stamps.Count());
        for (auto& c:commands) {
            placement::Point(c.mTarget.mPosition);
            if (c.mDirty) placement::Point(c.mVariable.mTarget.mPosition);
        }
        for (auto* bits:{&world.terrain.ground,&world.terrain.water})
            for (int row=0;row<16;++row) placement::Word(bits->mBits[row*bits->mStride]);
        producer.mBuilder=nullptr;
        target.mFootprint.mSizeX=target.mFootprint.mSizeZ=3;
        SOCellPos cell{5,4};
        placement::Word(ApplyStructureObstacle(sim,target,cell));
        placement::Word(HasStructureObstacle(sim,cell));
        placement::Word(q.Hash());
        placement::Word(i%3 ? RemoveStructureObstacle(sim,cell):RemoveStructureObstacle(sim,5,4));
        placement::Word(HasStructureObstacle(sim,cell));
        producer.mBuilder=&builder;
        world.paths.obstacles=nullptr;
        world.paths.costs.clear();
    }
};
} // namespace aineartest
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aineartest::Cases<aineartest::Native>(argc>1 ? std::atoi(argv[1]):512);
}
