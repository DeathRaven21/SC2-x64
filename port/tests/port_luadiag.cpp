#include "../src/moho/ScriptState.h"
#include "../src/moho/LuaDiagnostic.h"
#include "gpg/Log.h"
#include "gpg/RType.h"
#include "luadiag_fixture.h"
extern "C" {
#include <lua.h>
}

namespace diag {
struct Native final : gpg::LogTarget {
    Moho::ScriptState vm;
    lua_State* L=vm.Get();
    struct Flags final : gpg::REnumType { const char* GetName() const override { return "Flags"; } } type;
    gpg::RRef ref{&value,&type};
    static inline Native* current;
    static int Test(lua_State* L) {
        Check(current->L==L);
        current->Trace();
        Moho::LuaSetEnum(L,current->ref,choice);
        Check(!lua_gettop(L));
        return 0;
    }
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        Check(category==1);
        std::printf("log %s\n",text.c_str());
    }
    Native() {
        current=this;
        type.mPrefix="F_";
        for (int i=0;i<4;++i) type.AddEnum(names[i],1<<i);
        lua_pushcfunction(L,Test);
        lua_setglobal(L,"test");
        gpg::GetLogBuffer()->AddTarget(this);
    }
    void Trace() {
        int top=lua_gettop(L);
        std::printf("trace %s\n",Moho::LuaTraceback(L).c_str());
        Moho::LogLuaTraceback(L);
        Check(lua_gettop(L)==top);
    }
    std::string Quote(const char* text) { return Moho::LuaQuoteString(text); }
    void Run(const char* script,const char* name) {
        Check(!vm.Run(script,name) && !lua_gettop(L));
        lua_getglobal(L,"ok");
        lua_getglobal(L,"msg");
        if (!lua_toboolean(L,-2)) std::printf("err %s\n",lua_tostring(L,-1));
        lua_pop(L,2);
    }
};
} // namespace diag
int main(int argc,char** argv) {
    return diag::Run<diag::Native>(argc>1 ? std::atoi(argv[1]) : 512);
}
