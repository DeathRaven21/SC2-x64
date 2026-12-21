#pragma once
#include "aiplacement_fixture.h"
#include "ai_occupancy.h"
#include "ai_brain_lua.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/CUnitCommand.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/ReconBlip.h"
#include <windows.h>

namespace aiplacement {
using namespace aibrain64;
struct Data : Catalog {
    EntityCategory structures;
    mutable U queries=0;
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"STRUCTURE"));
        ++queries;
        return structures;
    }
};

struct Native : Host {
    buildcheck::World world;
    Data data;
    RUnitBlueprint target{"target",&data},obstacle{"obstacle",&data};
    RProjectileBlueprint generic{"generic",&data};
    Unit units[population],builders[slots];
    CUnitCommand commands[slots];
    CUnitMotion motion{units[0]};
    CAiReconDBImpl recon;
    ReconBlip blip;
    Vm game{*this};
    CAiBrain third;
    Army neutral{third,&sim};
    SimArmy* sides[3]{&game.army,&game.enemy,&neutral};
    bool nomass=false;
    const CommandLine& Arguments() const override { return nomass ? world.args:args; }
    Native() {
        game.Describe("CanBuildStructureAt","CanBuildStructureAt",true);
        game.Initialize(init);
        sim.mRules=&data;
        data.reply=&target;
        data.structures.mHelper.mRules=&data;
        data.structures.mSet.Add(32);
        obstacle.mBlueprintOrdinal=32;
        obstacle.mFootprint={2,2,15,0,0,-50,50};
        generic.mFootprint={2,3,15,0,0,-50,50};
        generic.mSizeX=1.5f;
        generic.mSizeZ=2.25f;
        for (U k=0;k<3;++k) sides[k]->mConstant.mIndex=indices[k];
        game.army.mVariable.mSets[2].Add(indices[1]);
        game.army.mRecon=&recon;
        for (U j=0;j<population;++j) {
            auto& u=units[j];
            world.Add(u,obstacle);
            u.mConstant.mEntity.value=j+1;
            u.mArmy=sides[j%3];
            recon.mBlips.emplace(j+1,&blip);
        }
        game.self.ReserveBuild(&builders[0],&commands[0],{0,0});
        game.self.mBuildSites.clear();
    }
    void Start(U i,const Board& board) {
        world.Begin(sim,target,board);
        nomass=board.noMass;
        for (U j=0;j<population;++j) {
            U f=Flags(i,j);
            auto& u=units[j];
            u.mVariable.mUnknown115=f&1;
            u.mUnknown1A1=f&2;
            u.mUnitMotion=f&4 ? &motion:nullptr;
            u.mUnitVariable.mUnknown20=f&8 ? 1ll<<51:0;
            world.Update(u,Location(i,j));
        }
        for (U j=0;j<slots;++j) {
            builders[j].mVariable.mUnknown115=j==1 || j==2;
            builders[j].mUnitVariable.mUnknown20=j==2 ? 1ll<<51:0;
            builders[j].mUnknown1A1=j==3;
            auto& command=commands[j];
            command.mConstant.mBlueprint=j%2 ? static_cast<REntityBlueprint*>(&obstacle):&generic;
            command.mTarget=SCommandTarget(Target(i,j));
        }
    }
    bool CheckSite(V pos,int side,int pad,bool noMass) {
        return game.self.CanBuildStructureAt(pos,target,EAlliance(side),pad,noMass ? &world.args:nullptr);
    }
    void Register(Reserve r) {
        game.self.ReserveBuild(r.unit<slots ? builders+r.unit:nullptr,
            r.command<slots ? commands+r.command:nullptr,{r.x,r.z});
    }
    void Expire(U u,U c) {
        WEAK_InvalidateAll(builders[u].IUnit::mWeakHead);
        WEAK_InvalidateAll(commands[c].mWeakHead);
    }
    void Show() {
        U hash=2166136261u;
        for (auto& entry:game.self.mBuildSites) {
            auto* builder=entry.second.mUnit.Get();
            auto* command=entry.second.mCommand.Get();
            hash=Trace(hash,entry.first.x,entry.first.y,builder ? U(builder-builders):slots,
                       command ? U(command-commands):slots);
        }
        std::printf("[%x]",hash);
    }
    std::string Script(const Board& b) {
        aibrain64::Run(game.vm,"sample("+std::to_string(b.center.x)+","+std::to_string(b.center.z)+")");
        return Result(game.vm)+" "+std::to_string(data.queries)+" "+data.lookup;
    }
    void Finish() {
        data.queries=0;
        game.self.mBuildSites.clear();
        for (auto& u:builders) Check(!u.IUnit::mWeakHead);
        for (auto& c:commands) Check(!c.mWeakHead);
    }
    ~Native() {
        data.reply=nullptr;
        aibrain64::Run(game.vm,"assert(brain:CanBuildStructureAt('missing',{8,0,8})==false)");
    }
};
} // namespace aiplacement
