#include "../src/moho/FrontEndData.h"
#include "../src/moho/ScriptState.h"
#include "frontenddata_fixture.h"
extern "C" {
#include <lua.h>
}

namespace frontenddata {
using namespace Moho;
struct Native {
    ScriptState owner,second;
    LuaInitGroups groups;
    FrontEndBindings forms{groups,owner.Get()};
    Native() {
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(owner.Get());
        RegisterFrontEndData(second.Get(),owner.Get());
    }
    void Errors() {
        Execute(false,trace);
        for (const char* fn:{"GetFrontEndData","SetFrontEndData"}) {
            auto text=Execute(false,std::string("local ok,err=pcall(")+fn+",'t','x');assert(not ok);result=err");
            std::printf("err:%s\n",text.c_str());
        }
    }
    std::string Execute(bool other,const std::string& code) {
        auto& state=other?second:owner;
        Check(!state.Run(code,"@fixture") && !lua_gettop(owner.Get()) && !lua_gettop(second.Get()));
        auto* L=state.Get();
        lua_getglobal(L,"result");
        auto text=std::string(lua_tostring(L,-1));
        lua_pop(L,1);
        return text;
    }
};
} // namespace frontenddata
int main(int argc,char** argv) { return frontenddata::Cases<frontenddata::Native>(argc,argv); }