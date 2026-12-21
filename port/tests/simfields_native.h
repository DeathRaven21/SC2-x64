#pragma once
#include "simfields_fixture.h"
#include "../src/moho/SimArchive.h"
#include "../src/moho/SimBoot.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/DecalBuffer.h"
#include "../src/moho/Disk.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRulesImpl.h"
#include "../src/moho/LaunchInfo.h"
#include "../src/moho/KoreReflection.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/SimulationControl.h"
#include "gpg/Bdf.h"
#include "gpg/LuaChunk.h"
extern "C" {
#include <lua.h>
}
using BaseIO=gpg::BdfIO;
#include "mapcosts_fixture.h"

namespace simfields {
using namespace gpg;
using namespace Moho;

struct Files final : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string Resolve(const char* name,DiskFileInfo* info) override { Check(!info);return mapcosts::Virtual(name); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};

inline void Run(lua_State* L,const char* code) {
    Check(!gpg::LoadLuaChunk(L,code,"@fixture") && !lua_pcall(L,0,0,0));
}
struct World {
    mapbdf::Reader files;
    SimBoot boot;
    Sim& sim=boot.State();
    STIMap* map;
    explicit World(RRuleGameRulesImpl& rules,Record d,bool read) {
        LaunchInfoNew launch;
        launch.mMap=std::make_unique<STIMap>(64,32);
        map=launch.mMap.get();
        launch.mRandomSeed=read ? 1:d.Owners().Seed();
        SimInit init{mapcosts::source,nullptr,&files};
        init.script=[](lua_State*,const char*) { return true; };
        init.terrain=[](STIMap&,lua_State*) { return true; };
        boot.InitializeMap(launch,rules,init);
        boot.PrepareRestore(launch);
        Check(SIM_FromLua(sim.mLua)==&sim);
        Run(sim.mLua,d.Script(read).c_str());
    }
    void Populate(Record d) {
        auto r=d.Owners();
        U spare=0x3f800000u+r.i;
        std::memcpy(&sim.mRandom->mSpare,&spare,sizeof spare);
        sim.mRandom->mHasSpare=bool((r.i>>5)&1);
        for (U j=0;j<r.Count();++j) {
            int x=r.Edge(j);
            sim.mResources->Add(EResourceType(1+((r.i+j)&1)),{x,-x,7+x,14-x});
        }
        Check(map->SetPlayableArea({int(d.Low()),2,54,29}));
        for (U j=0;j<d.Count();++j) {
            int k=int(d.Tick()+4*j);
            SIM_Control(sim).mSavedRects.push_back({k,k+1,k+2,k+3});
        }
        sim.mTick=int(d.Tick());
        sim.mCommandSequence=d.Sequence();
        sim.mConsole.mCheatsEnabled=d.Cheats();
        sim.mStopped=d.Stopped();
        U gravity=0x3f800000u+d.i;
        std::memcpy(&sim.mPhysConstants->mGravity.x,&gravity,sizeof gravity);
        sim.mPhysConstants->mGravity.y=-10;
    }
    void Validate(Record d,bool finish=true) {
        auto& s=sim;
        auto r=d.Owners();
        Check(s.mRandom && s.mResources && s.mCommandManager && s.mResearchCommands && s.mEntities);
        Check(mapcosts::Bits(s.mRandom->mSpare)==0x3f800000u+r.i);
        Check(s.mRandom->mHasSpare==bool((r.i>>5)&1));
        CRandomStream expected(r.Seed());
        Check(s.mRandom->mTwister.Next()==expected.mTwister.Next());
        Check(s.mResources->Deposits().size()==r.Count());
        for (U j=0;j<r.Count();++j) {
            auto& item=s.mResources->Deposits()[j];
            Check(item.area.x0==r.Edge(j) && item.type==EResourceType(1+((r.i+j)&1)));
        }
        Check(s.mCommandManager->mSim==&s && s.mResearchCommands->mSim==&s);
        auto area=map->PlayableArea();
        Check(area.x0==int(d.Low()) && area.y0==2 && area.x1==54 && area.y1==29);
        auto& control=SIM_Control(sim);
        for (auto* updates:{&control.mFrameRects,&control.mSavedRects}) {
            Check(updates->size()==d.Count());
            for (U j=0;j<d.Count();++j) {
                auto rect=updates->at(j);
                int k=int(d.Tick()+4*j);
                Check(rect.x0==k && rect.y0==k+1 && rect.x1==k+2 && rect.y1==k+3);
            }
        }
        Check(s.mTick==int(d.Tick()) && s.mCommandSequence==d.Sequence());
        Check(s.mConsole.mCheatsEnabled==d.Cheats() && s.mStopped==d.Stopped());
        Check(mapcosts::Bits(s.mPhysConstants->mGravity.x)==0x3f800000u+d.i);
        Check(s.mEffects && control.decals && control.decals->mSim==&s);
        Check(!s.mGraphs && !s.mConstruction && !s.mSkirmish);
        Check(!lua_gettop(s.mLua));
        Run(s.mLua,d.Verify().c_str());
        if (finish) boot.FinishRestore();
    }
};

struct Host {
    ScriptState source;
    RRuleGameRulesImpl rules{source.Get()};
    RType* type=RTYPE_Of<Sim>();
    Host() {
        Check(type->mVersion==2 && type->mSerLoad && type->mSerSave);
        mapcosts::Case costs;
        costs.w=64;costs.h=32;
        costs.BuildPayload(2,0,true);
    }
};
} // namespace simfields
