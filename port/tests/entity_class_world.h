#pragma once
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/Disk.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntityScript.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UnitBlueprint.h"
#include "gpg/Log.h"
#include "entityclass_fixture.h"
extern "C" {
#include <lua.h>
}

namespace entityclass {
using namespace Moho;
struct Files final : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string Resolve(const char*,DiskFileInfo*) override { std::abort(); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char* name,DiskFileInfo* info) override { Check(!info);return Info(name); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
struct Warnings : gpg::LogTarget {
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        Check(category==1);
        Warning(text.c_str());
    }
};
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Other : REntityBlueprint {
    using REntityBlueprint::REntityBlueprint;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<REntityBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};

struct World {
    ScriptState vm;
    lua_State* L=vm.Get();
    Warnings warnings;
    Spec spec;
    RUnitBlueprint unit{"unit",&spec};
    RProjectileBlueprint shot{"shot",&spec};
    RPropBlueprint prop{"prop",&spec};
    Other other{"misc",&spec};
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    gpg::BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    EntityDB db;
    World() {
        DISK_SetFileSystem(std::make_unique<Files>());
        gpg::GetLogBuffer()->AddTarget(&warnings);
        CScriptObject::Register(L);
        lua_settop(L,0);
        Check(!vm.Run(setup,"@entityclass"));
        sim.mLua=L;
        sim.mOccupancy=&map;
        sim.mEntities=&db;
    }
    ~World() {
        gpg::GetLogBuffer()->RemoveTarget(&warnings);
        DISK_SetFileSystem({});
    }
};
} // namespace entityclass
