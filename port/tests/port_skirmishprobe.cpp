// Companion to check_skirmish_probe.py. The checker stages the same Lua
// probe that produced the PC log, alongside the verified map and scripts.
// A sample from Lua runs inside the tick. Reading entities after Advance()
// instead can include later movement, damage or even newly spawned units.
#include "stock_skirmish_native.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>

namespace {
using namespace stockskirmish;

int Record(lua_State* state) {
    const char* line=lua_tostring(state,1);
    if (line) std::puts(line);
    return 0;
}

void Observe(Moho::Sim& sim,freshproduction::LocalClient& client) {
    std::ifstream file("recorder.lua",std::ios::binary);
    Require(file.good(),"missing staged Lua recorder");
    std::string source="local LOG=REC_LOG\n";
    source.append(std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>());
    Require(!file.bad(),"failed to read Lua recorder");
    PublishFrames(sim,client);
    while (sim.mTick<8880 && !sim.mStopped) {
        // ForkThread first runs on the next tick. Let the unmodified
        // recorder schedule all subsequent samples with WaitTicks(10).
        if (sim.mTick==608) {
            lua_pushcfunction(sim.mLua,Record);
            lua_setglobal(sim.mLua,"REC_LOG");
            Script(sim.mLua,source.c_str());
            lua_pushnil(sim.mLua);
            lua_setglobal(sim.mLua,"REC_LOG");
        }
        int before=sim.mTick;
        client.Advance();
        Require((sim.mStopped || sim.mTick==before+1) && !lua_gettop(sim.mLua),
                "recorded skirmish did not advance cleanly");
    }
    if (sim.mStopped) {
        Require(sim.mOthersEjected,"stopped without a result");
        Script(sim.mLua,"assert(ArmyBrains[1]:IsDefeated() and not ArmyBrains[2]:IsDefeated())");
        std::printf("REC STOP %d defeat\n",int(sim.mTick));
    }
}
}

int main(int argc,char** argv) {
    if (argc!=2 || (std::strcmp(argv[1],"--idle") && std::strcmp(argv[1],"--ai"))) return 2;
    try {
        return stockskirmish::Run(!std::strcmp(argv[1],"--ai"),Observe,nullptr,nullptr,nullptr,false);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"%s\n",e.what());
        return 1;
    }
}
