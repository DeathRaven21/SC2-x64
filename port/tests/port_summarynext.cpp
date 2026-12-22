#include "CampaignSummary.h"
#include "ScriptState.h"
#include "summarynext_fixture.h"
extern "C" {
#include <lua.h>
}

namespace summarynext {
using namespace Moho;
struct Native {
    ScriptState vm;
    CampaignSummaryHost host;
    CampaignSummary summary{host};
    Native() {
        Check(!vm.Run(setup,"@summarynext"));
        host.lua=vm.Get();
    }
    bool Next(Trial t,std::string& out) {
        Check(!vm.Run(t.Init(),"@case"));
        lua_getglobal(host.lua,"campaign");
        summary.campaign=LuaObject(host.lua,-1);
        lua_pop(host.lua,1);
        summary.operation=t.Current();
        bool success=summary.NextOperation(out);
        Check(!lua_gettop(host.lua));
        return success;
    }
};
} // namespace summarynext

int main(int argc,char** argv) { return summarynext::Run<summarynext::Native>(argc,argv); }
