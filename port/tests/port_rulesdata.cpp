#include "rule_entities.h"
#include "../src/moho/DiskBootstrap.h"
#include "rulesdata_fixture.h"
#include "stock_simulation_native.h"
#include "stock_skirmish_native.h"
#include "stock_transport_native.h"
#include "stock_army_native.h"
#include "stock_world_native.h"
#include "stock_file_native.h"

namespace rulesdata {
using namespace bindtest;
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
                    !std::strcmp(argv[1],"--skirmish-archive")))) {
        try {
            if (writing || reading)
                return stockfiles::Run(writing,reading ? std::atoi(argv[2]):0,liveWrite || liveRead);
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
