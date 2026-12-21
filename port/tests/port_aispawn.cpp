#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "aispawn_fixture.h"
#include "../src/moho/SimSpawn.h"
#include <windows.h>

namespace aispawn {
using namespace aibrain64;
struct Data : Catalog {
    EntityCategory hydro;
    mutable U queries=0;
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"HYDROCARBON"));
        ++queries;
        return hydro;
    }
};

struct Native : Host,SimSpawnService {
    buildcheck::World world;
    Data data,independent;
    mutable Sim context;
    bool split=false;
    Sim* Simulation(lua_State* L,CAiBrain& owner) const override {
        if (split) return &context;
        return Host::Simulation(L,owner);
    }
    RUnitBlueprint target{"target",&data};
    Vm game{*this};
    Unit created;
    U calls=0;
    float pose[7]{};
    int mode=0;
    bool a=false,b=false,flag=false,noMass=false;
    const CommandLine& Arguments() const override { return noMass ? world.args:args; }
    Unit* ConstructUnit(const SUnitCreationData& c) override {
        Check(c.mArmy==&game.army && c.mBlueprint==&target && !c.mBuilder && !c.mData.State());
        ++calls;
        std::memcpy(pose,&c.mPose,sizeof pose);
        mode=c.mMode;
        a=c.mFlag24;
        b=c.mFlag25;
        flag=c.mFlag30;
        return &created;
    }
    void Add(U type,gpg::Rect2i rect) { world.resources.Add(EResourceType(type),rect); }
    Native() {
        game.Describe("CreateResourceBuildingNearest","CreateResourceBuildingNearest",true);
        game.Initialize(init);
        sim.mSpawn=this;
        sim.mRules=&data;
        data.reply=&target;
        data.hydro.mHelper.mRules=&data;
        data.hydro.mSet.Add(33);
        Check(created.CScriptObject::Attach(Global(game.L,"created")));
        Deposits(*this);
        data.reply=nullptr;
        Run(game.vm,"assert(brain:CreateResourceBuildingNearest('bad',0,0)==nil)");
        data.reply=&target;
        independent.reply=&target;
        context.mRules=&independent;
        context.mSpawn=this;
        context.mResources=&world.resources;
        context.mMap=&world.terrain.map;
    }
    void Step(U i,const Board& board) {
        split=i&8;
        data.queries=independent.queries=calls=0;
        data.lookup.clear();
        independent.lookup.clear();
        a=b=flag=false;
        mode=0;
        std::fill_n(pose,7,0.f);
        noMass=board.noMass;
        game.army.SetIgnoreUnitCap(Ignore(i));
        world.Begin(sim,target,board);
        target.mBlueprintOrdinal=Ordinal(i);
        Run(game.vm,Script(i));
        Output(i,data.queries,data.lookup+"/"+independent.lookup,Result(game.vm),calls,pose,a,b,mode,flag);
    }
};
} // namespace aispawn
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aispawn::Cases<aispawn::Native>(argc>1 ? std::atoi(argv[1]):512);
}
