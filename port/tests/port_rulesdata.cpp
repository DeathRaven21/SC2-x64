#include "rule_entities.h"
#include "../src/moho/DiskBootstrap.h"
#include "rulesdata_fixture.h"
#include "stock_simulation_native.h"
#include "stock_skirmish_native.h"
#include "stock_transport_native.h"
#include "stock_reclaim_native.h"
#include "stock_combat_native.h"
#include "stock_army_native.h"
#include "stock_world_native.h"
#include "stock_file_native.h"
#include "../src/moho/SimEconomy.h"

namespace rulesdata {
using namespace bindtest;

// Sample the same fields exposed through the PC economy and unit Lua
// getters. Read the actual tick list from the recording. The interval
// printed in a REC header need not equal the distance between samples.
static void Samples(Moho::Sim& sim,freshproduction::LocalClient& client) {
    stockskirmish::PublishFrames(sim,client);
    int target;
    while (std::scanf("%d",&target)==1) {
        stockskirmish::Require(target>sim.mTick,"expected increasing sample ticks");
        while (sim.mTick<target && !sim.mStopped) {
            int before=sim.mTick;
            client.Advance();
            stockskirmish::Require((sim.mStopped || sim.mTick==before+1) && !lua_gettop(sim.mLua),
                                   "sampled skirmish did not advance");
        }
        if (sim.mTick!=target) break;
        for (unsigned army=0;army<sim.mArmies.size();++army) {
            auto* economy=sim.mArmies[army]->GetEconomy();
            stockskirmish::Require(economy!=nullptr,"missing army economy");
            auto* values=economy->mTotals.mValues;
            std::printf("REC E %d %u %.1f %.1f %.1f %.1f %.1f\n",target,army+1,
                        values[0].mMass,values[0].mEnergy,values[0].mResearch,
                        values[1].mMass,values[1].mEnergy);
            for (auto& [id,e]:sim.mEntities->ArmyRange(army)) {
                auto* u=e?e->AsUnit():nullptr;
                if (!u || u->IsDead()) continue;
                auto p=u->GetPosition();
                auto& v=u->mVariable;
                std::printf("REC U %d %u %u %s %.1f %.1f %.0f %.0f %.2f\n",
                            target,army+1,id,u->GetUnitBlueprint()->mBlueprintId.c_str(),
                            p.x,p.z,v.mUnknown1C[0],v.mUnknown1C[1],v.mUnknown64);
            }
        }
    }
    if (sim.mStopped) {
        stockskirmish::Require(sim.mOthersEjected,"sample player stopped without a result");
        stockskirmish::Script(sim.mLua,
            "assert(ArmyBrains[1]:IsDefeated() and not ArmyBrains[2]:IsDefeated())");
        std::printf("REC STOP %d defeat\n",int(sim.mTick));
    }
}
struct Files final : VirtualFiles {
    std::string Resolve(const char* name,DiskFileInfo* info) override {
        Check(!info);
        if (!std::strncmp(name,"/textures/ui/common/game/strategicicons/",40)) return name;
        return meshbp::Resolve(name);
    }
};
struct Driver : EntitiesSession {
    using EntitiesSession::EntitiesSession;
    void Simulation(const char* name) { stocksim::Native(*rules,name); }
    bool Next(std::string& source,std::string& kind) {
        auto* state=rules->State();
        if (!bpdata::Read(stdin,state,source,kind)) return false;
        lua_setglobal(state,"input");
        return true;
    }
    template<class T> void Effects(const RuleEffectIndex<T>& index) {
        for (auto& entry:index) {
            auto* obj=entry.second;
            Check(obj && obj->mSpec==rules.get());
            Emit(obj->GetClass()->GetName(),obj->mBlueprintId.mName,U32(entry.first)+Snapshot(obj));
        }
    }
    void Report() {
        rules->Collect();
        for (int i=0;i<rules->NextBlueprintOrdinal();++i) {
            auto* obj=rules->AtOrdinal(i);
            Check(obj && obj->mBlueprintOrdinal==i);
            auto result=U32(unsigned(i));
            if (auto* unit=dynamic_cast<RUnitBlueprint*>(obj)) {
                result+=U32(unsigned(unit->mResolvedWeapons.size()));
                for (auto* w:unit->mResolvedWeapons) {
                    Check(w==rules->AtOrdinal(w->mBlueprintOrdinal));
                    result+=U32(unsigned(w->mBlueprintOrdinal));
                }
                result+=Build(*unit);
            }
            if (auto* weapon=dynamic_cast<RWeaponBlueprint*>(obj)) result+=U32(weapon->mSalvoSize);
            auto value=obj->GetLuaObject(rules->State());
            Check(value.Push());
            result+=Text(bpdata::Export(rules->State(),-1));
            lua_pop(rules->State(),1);
            Emit(obj->GetClass()->GetName(),obj->mBlueprintId,result+Snapshot(obj));
        }
        Effects(rules->mTrails);
        Effects(rules->mEmitters);
        Effects(rules->mBeams);
        for (auto& [name,value]:rules->mCategories.Entries()) Emit("category",name,Category(value));
    }
};
}
int main(int argc,char** argv) {
    const bool liveWrite=argc==2 && !std::strcmp(argv[1],"--skirmish-write-live");
    const bool liveRead=argc==3 && !std::strcmp(argv[1],"--skirmish-read-live");
    const bool writing=liveWrite || (argc==2 && !std::strcmp(argv[1],"--skirmish-write"));
    const bool reading=liveRead || (argc==3 && !std::strcmp(argv[1],"--skirmish-read"));
    if (writing || reading || (argc==2 && (!std::strcmp(argv[1],"--skirmish-ai") || !std::strcmp(argv[1],"--skirmish-human") ||
                    !std::strcmp(argv[1],"--skirmish-transport") || !std::strcmp(argv[1],"--skirmish-world") ||
                    !std::strcmp(argv[1],"--skirmish-samples") || !std::strcmp(argv[1],"--skirmish-samples-ai") ||
                    !std::strcmp(argv[1],"--skirmish-formation") || !std::strcmp(argv[1],"--skirmish-experimental") ||
                    !std::strcmp(argv[1],"--skirmish-defense") || !std::strcmp(argv[1],"--skirmish-reclaim") ||
                    !std::strcmp(argv[1],"--skirmish-archive")))) {
        try {
            if (!std::strcmp(argv[1],"--skirmish-samples") || !std::strcmp(argv[1],"--skirmish-samples-ai"))
                return stockskirmish::Run(!std::strcmp(argv[1],"--skirmish-samples-ai"),
                                          rulesdata::Samples,nullptr,nullptr,nullptr,false);
            if (writing || reading)
                return stockfiles::Run(writing,reading ? std::atoi(argv[2]):0,liveWrite || liveRead);
            if (!std::strcmp(argv[1],"--skirmish-formation"))
                return stockskirmish::Run(false,stockcombat::Formation);
            if (!std::strcmp(argv[1],"--skirmish-experimental"))
                return stockskirmish::Run(false,stockcombat::Experimental);
            if (!std::strcmp(argv[1],"--skirmish-defense"))
                return stockskirmish::Run(false,stockcombat::Defense);
            if (!std::strcmp(argv[1],"--skirmish-reclaim"))
                return stockskirmish::Run(false,stockreclaim::Collect);
            if (!std::strcmp(argv[1],"--skirmish-transport"))
                return stockskirmish::Run(false,stocktransport::Trip);
            if (!std::strcmp(argv[1],"--skirmish-world"))
                return stockskirmish::Run(true,stockworld::Archive);
            if (!std::strcmp(argv[1],"--skirmish-archive"))
                return stockskirmish::Run(true,stockarmy::Archive);
            return stockskirmish::Run(!std::strcmp(argv[1],"--skirmish-ai"));
        } catch (const std::exception& e) {
            std::fprintf(stderr,"skirmish failed: %s\n",e.what());
            return 1;
        }
    }
    bindtest::Entities host;
    if (rulesdata::FromFiles(argc,argv)) {
        using namespace Moho;
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        DISK_GetFileSystem()->AddSearchPath("data","/",true);
        if (argc>3) DISK_GetFileSystem()->AddSearchPath(argv[3],"/",false);
        if (rulesdata::SimFiles(argc,argv))
            DISK_GetFileSystem()->AddSearchPath("loc.scd","/",false);
        return rulesdata::FromDisk<rulesdata::Driver>(argc,argv);
    }
    Moho::DISK_SetFileSystem(std::make_unique<rulesdata::Files>());
    return rulesdata::Run<rulesdata::Driver>(argc,argv);
}
