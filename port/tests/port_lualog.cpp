#include "../src/moho/LuaLog.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/ConsoleOutput.h"
#include "gpg/Log.h"
#include "lualog_fixture.h"
extern "C" {
#include <lua.h>
}

namespace lualog {
using namespace Moho;
struct Target : gpg::LogTarget {
    void OnMessage(int category,const std::string& text,const std::vector<std::string>& context,int) override {
        Check(category==1 && context.empty());
        Emit('L',text.c_str());
    }
};
struct Handler : IConOutputHandler {
    bool literal=false;
    void Output(const char* line) override {
        if (literal) {
            Check(std::string(line)=="%d %s %n %");
            literal=false;
        } else Emit('C',line);
    }
};

struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Handler output;
    Target target;
    Native() {
        MainThreadDispatcher().RegisterCurrentThread();
        AddConsoleOutputHandler(output);
        gpg::GetLogBuffer()->AddTarget(&target);
        RegisterLuaLog(L);
        RegisterLuaPrint(L);
        Metadata(LuaPrintBinding.name,"<global>",LuaPrintBinding.Help());
        for (auto& b:LuaLogBindings) Metadata(b.name,"<global>",b.Help());
    }
    void Direct() {
        lua_pushliteral(L,"direct");
        lua_pushliteral(L,"arg");
        for (auto* b:{&LuaPrintBinding,&LuaLogBindings[0],&LuaLogBindings[1],&LuaLogBindings[2]})
            Check(!b->callback(L) && lua_gettop(L)==2);
        lua_settop(L,0);
        output.literal=true;
        Run("print('%d %s %n %%')");
        Check(!output.literal);
        Run("local f=tostring; tostring=function() error('bad') end; assert(not pcall(LOG,{})); "
            "tostring=function() end; assert(not pcall(print,true)); tostring=f");
    }
    void Run(const std::string& code) {
        if (!vm.Run(code,"@fixture") && !lua_gettop(L)) return;
        auto* error=lua_tostring(L,-1);
        std::fprintf(stderr,"lualog: %s\n",error?error:"stack");
        std::abort();
    }
};
} // namespace lualog

int main(int argc,char** argv) {
    return lualog::Run<lualog::Native>(argc>1 ? std::atoi(argv[1]) : 128);
}
