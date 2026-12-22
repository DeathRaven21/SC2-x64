#include "../src/moho/MauiLazyVar.h"
#include "../src/moho/ScriptState.h"
#include "mauilazy_fixture.h"
extern "C" {
#include <lua.h>
}

namespace mauilazy {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    MauiLazyVar value;
    Native() { Check(value.Get()==0); }
    void Run(const char* s) { Check(!lua_gettop(L) && !vm.Run(s,"@lazy")); }
    void Create() { value=MauiLazyVar(L); }
    float Get() { return value.Get(); }
    void Set(float x) { value.Set(x); }
    std::string Trace() {
        lua_getglobal(L,"trace");
        std::string text=lua_tostring(L,-1);
        lua_pop(L,1);
        return text;
    }
};
} // namespace mauilazy

int main(int argc,char** argv) { return mauilazy::Cases<mauilazy::Native>(argc,argv); }
