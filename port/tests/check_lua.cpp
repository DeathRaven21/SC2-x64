// Offline load test. Only the fixed fixture below is executed. Files passed
// over stdin are parsed or loaded and discarded, without standard libraries.
#include "../include/gpg/LuaChunk.h"
#include <cstdint>
#include <cstdio>
#include <vector>
#include <fcntl.h>
#include <io.h>

static_assert(sizeof(void*)==8 && sizeof(lua_Number)==4);
static constexpr char fixture[]=R"(
local total = 0
for k, v in {11, 12, 13, 14} do
    if k != 2 then continue end
    total = total + v
end
local a = {}
return total == 12 and a.absent.field == nil and not (nil < 0)
    and true < 1 and 1 < "x" and (16777216 + 1) == 16777216
)";

int main() {
    _setmode(_fileno(stdin),_O_BINARY);
    lua_State* L=luaL_newstate();
    if (!L) return 2;
    if (gpg::LoadLuaChunk(L,fixture,"syntax") || lua_pcall(L,0,1,0) || !lua_toboolean(L,1)) {
        std::fprintf(stderr,"Lua syntax or number semantics check failed\n");
        lua_close(L);
        return 3;
    }
    lua_settop(L,0);
    unsigned binaries=0, sources=0, errors=0, signatures=0;
    std::vector<char> name, data;
    for (;;) {
        std::uint32_t dims[2];
        if (std::fread(dims,sizeof(std::uint32_t),2,stdin)!=2) { lua_close(L); return 4; }
        if (!dims[0] && !dims[1]) break;
        if (dims[0]>65535 || dims[1]>(64u<<20)) { lua_close(L); return 5; }
        name.resize(dims[0]+1);
        data.resize(dims[1]+1);
        if (std::fread(name.data(),1,dims[0],stdin)!=dims[0] ||
            std::fread(data.data(),1,dims[1],stdin)!=dims[1]) { lua_close(L); return 6; }
        name.back()=0;
        data.back()=0;
        if (dims[1]>=3 && std::string_view(data.data(),3)=="\xef\xbb\xbf") ++signatures;
        if (gpg::LoadLuaChunk(L,{data.data(),dims[1]},name.data())) {
            if (++errors<=30) std::fprintf(stderr,"%s  %s\n",name.data(),lua_tostring(L,-1));
        } else if (data.front()==27) ++binaries;
        else ++sources;
        lua_settop(L,0);
    }
    std::printf("Loaded %u binary chunks and %u source chunks (%u UTF-8 signatures), %u failures\n",binaries,sources,signatures,errors);
    lua_close(L);
    return (errors || !binaries || !sources) ? 1 : 0;
}
