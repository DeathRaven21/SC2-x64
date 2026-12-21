#pragma once
#include "armycreate_native.h"
#include "../src/moho/AbilityEffects.h"
#include "../src/moho/EffectManager.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/SimBeat.h"
#include "../src/moho/SimBoot.h"
#include "../src/moho/ScrDiskWatcher.h"
#include "../src/moho/LuaTransfer.h"
#include "../src/moho/GameRulesImpl.h"
#include "../src/moho/Disk.h"
#include "gpg/Bdf.h"
#include "gpg/LuaChunk.h"
using BaseIO=gpg::BdfIO;
#include "freshgame_fixture.h"

namespace freshgame {
struct Files : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string Resolve(const char* name,DiskFileInfo* info) override { Require(!info);return ResolvePath(name); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};

inline void Run(lua_State* L,const char* code) {
    Require(!gpg::LoadLuaChunk(L,code,"@fixture") && !lua_pcall(L,0,0,0));
}
static const Request* request;
inline bool Load(lua_State* L,const char* path) {
    Run(L,request->Script(path).c_str());
    return true;
}
inline void Trace(lua_State* L) {
    lua_getglobal(L,"result");Name(lua_tostring(L,-1));lua_pop(L,1);
}
inline void Prepare(LaunchInfoNew& launch,ScriptState& source,const Request& d,HeightMap* heights=nullptr) {
    request=&d;
    auto* src=source.Get();
    Run(src,d.Setup().c_str());
    auto encode=[src](const std::string& name) {
        lua_getglobal(src,name.c_str());
        auto text=LuaEncode(LuaObject(src,-1));
        lua_pop(src,1);
        return text;
    };
    if (heights) {
        Require(heights->Width()==int(d.map.w+1) && heights->Height()==int(d.map.h+1));
        Require(d.map.heights.size()==(d.map.w+1)*(d.map.h+1));
        std::copy(d.map.heights.begin(),d.map.heights.end(),heights->Data());
        // This map borrows a read-only height field. Populate its range
        // hierarchy before handing it to simulation and collision queries.
        heights->UpdateRanges({0,0,int(d.map.w),int(d.map.h)});
        launch.mMap=std::make_unique<STIMap>(*heights);
    } else launch.mMap=std::make_unique<STIMap>(d.map.w,d.map.h);
    if (d.map.hasWater) launch.mMap->SetWater(true,d.map.elevation);
    launch.mUnknown68=int(d.focusArmy);
    launch.mUnknown6c="en";
    launch.mScenarioInfo=encode("ScenarioInfo");
    for (U i=0;i<d.count;++i) {
        launch.mArmies.push_back(Launch(d.mask+i));
        launch.mTeamInfo.push_back(encode("setup"+std::to_string(i)));
    }
    launch.mRandomSeed=d.seed;
}
} // namespace freshgame
