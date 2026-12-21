#include "../src/moho/STIMap.h"
#include "../src/moho/DiskBootstrap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/LuaObject.h"
#include "terraintypes_fixture.h"
extern "C" {
#include <lua.h>
}

namespace terrainlua {
using namespace Moho;
struct VM {
    ScriptState state;
    STIMap map{16,16};

    explicit VM(const char* dir) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        DISK_GetFileSystem()->AddSearchPath(dir,"/lua/common",true);
        for (U i=0;i<256;++i) map.SetTerrainType(i%16,i/16,std::uint8_t(i));
    }
    ~VM() { DISK_SetFileSystem({}); }
    void Read() { Expect(map.LoadTerrainTypes(state.Get())); }
    U Size() const { return U(map.TypeCount()); }
    U Token(U index) {
        auto entry=map.TerrainDefinition(std::uint8_t(index));
        Expect(entry && entry->Push());
        auto L=state.Get();
        U token=0;
        if (!lua_isnil(L,-1)) {
            Expect(lua_istable(L,-1));
            lua_getfield(L,-1,"Token");
            token=U(lua_tointeger(L,-1));
            lua_pop(L,1);
        }
        lua_pop(L,1);
        return token;
    }
    U Blocked(U i) { return map.IsBlocking(i%16,i/16); }
    void CheckStack() { Expect(lua_gettop(state.Get())==0); }
};
} // namespace terrainlua

int main(int argc,char** argv) {
    return terrainlua::Run<terrainlua::VM>(argc>1 ? std::atoi(argv[1]) : 128);
}
