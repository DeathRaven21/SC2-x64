#pragma once
#include "freshgame_native.h"
#include "rule_entities.h"
#include "freshproduction_fixture.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandDecoder.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntityRuntime.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include <algorithm>
#include <cerrno>
#include <direct.h>
#include <process.h>
#include "../src/moho/UnitEconomyLua.h"

namespace freshproduction {
struct Files : freshgame::Files {
    static std::string MakeDirectory() {
        // Windows may reuse a PID before a failed test's folder is removed.
        auto stem="freshproduction_"+std::to_string(_getpid());
        for (unsigned attempt=0;;++attempt) {
            auto dir=stem+"_"+std::to_string(attempt);
            if (!_mkdir(dir.c_str())) return dir;
            Verify(errno==EEXIST && attempt<1024);
        }
    }
    const std::string folder=MakeDirectory();
    const std::string path=folder+"/TerrainTypes.lua";
    Files() {
        auto* f=std::fopen(path.c_str(),"wb");
        Verify(f && std::fputs(terrain,f)>=0 && !std::fclose(f));
    }
    ~Files() override {
        Verify(!std::remove(path.c_str()) && !_rmdir(folder.c_str()));
    }
    std::string Resolve(const char* path,DiskFileInfo* info) override {
        if (!std::strncmp(path,"/maps/",6)) return freshgame::Files::Resolve(path,info);
        if (!std::strcmp(path,"/lua/common/TerrainTypes.lua")) return this->path;
        return {};
    }
    bool GetInfo(const char* path,DiskFileInfo*) override { return !std::strcmp(path,"/class.lua"); }
};
inline bool Script(lua_State* L,const char* path) {
    if (!std::strcmp(path,"/lua/simInit.lua")) {
        Verify(UnitMethods().Get(L).Push());
        lua_setglobal(L,"unit_methods");
    }
    return Load(L,path);
}
} // namespace freshproduction
