#pragma once
#include "../src/moho/SimBoot.h"
#include "../src/moho/LaunchInfo.h"
#include "../src/moho/LanguageSettings.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/CommandPath.h"
#include "stock_simulation.h"
#include "gpg/LuaChunk.h"

namespace stocksim {
inline void Native(Moho::RRuleGameRulesImpl& rules,const char* mapName) {
    using namespace Moho;
    LaunchInfoNew launch;
    launch.mMap=STIMap::LoadTerrain(mapName);
    if (!launch.mMap) {
        std::fprintf(stderr,"cannot load terrain %s\n",mapName);
        std::abort();
    }
    launch.mUnknown6c="us";
    SimBoot boot;
    SimInit init;
    init.mapName=mapName;
    boot.InitializeMap(launch,rules,init);
    auto& sim=boot.State();
    auto* L=sim.mLua;
    bpdata::Check(!launch.mMap && sim.mMap && sim.mRules==&rules && L && SIM_FromLua(L)==&sim);
    for (auto* code:{Validate,RoundTrip}) {
        if (gpg::LoadLuaChunk(L,code,"@simulation") || lua_pcall(L,0,0,0) || lua_gettop(L)) {
            std::fprintf(stderr,"simulation startup: %s\n",lua_tostring(L,-1));
            std::abort();
        }
    }
    auto& ui=LanguageSettings::Get();
    bpdata::Check(ui.GetLanguageId()=="us" && ui.subtitleChannel==0);
    for (auto* key:{"simSummary","simTables"}) {
        lua_getglobal(L,key);
        bptest::Print(bpdata::Export(L,-1),true);
        lua_pop(L,1);
    }
    auto& map=*sim.mMap;
    unsigned types=0;
    for (unsigned i=0;i<256;++i) {
        auto* entry=map.TerrainDefinition(std::uint8_t(i));
        if (entry && entry->Push()) {
            if (lua_istable(L,-1)) ++types;
            lua_pop(L,1);
        }
    }
    bpdata::Check(sim.mPathGrids && types>0);
    auto& grids=*sim.mPathGrids;
    auto w=map.Width(),h=map.Height();
    bpdata::Check(!grids.costs.empty() && grids.costs.size()==grids.regions.size());
    using bpdata::U32;
    bptest::Print(U32(w)+U32(h)+U32(map.HasWater())+U32(sim.mWaterChecks)+
                  U32(types)+U32(unsigned(grids.costs.size())),true);
    auto bytes=[](const void* data,std::size_t size) {
        bptest::Print(std::string(static_cast<const char*>(data),size),true);
    };
    auto& field=map.Heights();
    bpdata::Check(field.Width()==w+1 && field.Height()==h+1 && map.Cells().size()==std::size_t(w)*h);
    bytes(field.Data(),std::size_t(w+1)*(h+1)*sizeof(*field.Data()));
    bytes(map.Cells().data(),map.Cells().size());
    for (std::size_t i=0;i<grids.costs.size();++i) {
        for (auto* layer:{grids.costs[i],grids.regions[i]}) {
            bpdata::Check(layer && layer->width==w && layer->height==h);
            bytes(layer->data,std::size_t(w)*h);
        }
    }
}
}
