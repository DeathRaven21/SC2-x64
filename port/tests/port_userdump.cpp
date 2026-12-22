#include "../src/moho/UserDumpLua.h"
#include "gpg/Log.h"
#include "userdump_fixture.h"
#include <sstream>
extern "C" {
#include <lua.h>
}
namespace dumptest {
using namespace Moho;
class Memory final : public std::ostream {
    struct Buffer : std::stringbuf {
        int sync() override { Written(str());str("");return 0; }
    } storage;
public:
    Memory() : std::ostream(nullptr) { rdbuf(&storage); }
    ~Memory() override { Check(storage.str().empty());Closed(); }
};
struct Native final : gpg::LogTarget {
    CUserPrefs prefs;
    UserDumpLua host{prefs};
    LuaInitGroups groups;
    UserDumpBindings bindings{groups,host};
    ScriptState vm;
    Native() {
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
        gpg::GetLogBuffer()->AddTarget(this);
        host.open=[](const char* name)->std::unique_ptr<std::ostream> {
            if (!Opened(name)) return {};
            return std::make_unique<Memory>();
        };
    }
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        Logged(category,text);
    }
    std::string Eval(U i) {
        auto* L=vm.Get();
        if (i==1) host.Register(L);
        prefs.WriteInt("test",int(i));
        if (vm.Run(Source(i),"@dump")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));std::abort();
        }
        Check(!host.Active() && !lua_gettop(L) && !lua_gettop(prefs.State()));
        lua_getglobal(L,"result");
        std::string text=lua_tostring(L,-1);
        lua_pop(L,1);
        return text;
    }
};
} // namespace dumptest
int main(int argc,char** argv) { return dumptest::Run<dumptest::Native>(argc,argv); }
