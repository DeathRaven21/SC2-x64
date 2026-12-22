#include "../src/moho/UIBrowserLua.h"
#include "../src/moho/ScriptState.h"
#include "uibrowser_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uibrowser {
using namespace Moho;
struct Native final : UIBrowserHost {
    ScriptState vm;
    Trial current;
    LuaInitGroups groups;
    UIBrowserBindings bindings{groups,*this};
    Native() {
        auto* f=groups.user.First();
        std::printf("%s %s %s\n",f->Name(),f->Category(),f->Help());
        groups.user.Apply(vm.Get());
    }
    std::optional<std::wstring> ParseProtocol(const wchar_t* url) override {
        Print(url);
        if (current.Invalid()) return {};
        return current.Protocol();
    }
    std::vector<std::wstring> Protocols() const override { return current.Configured(); }
    void Open(const wchar_t* operation,const wchar_t* url,int show) override {
        Print(operation);
        Print(url);
        std::printf("%d",show);
    }
    void Run(Trial t) {
        current=t;
        if (t.i==1) RegisterUIBrowserLua(vm.Get(),*this);
        Check(!vm.Run(t.Script(),"@fixture") && !lua_gettop(vm.Get()));
    }
};
} // namespace uibrowser
int main(int argc,char** argv) { return uibrowser::Run<uibrowser::Native>(argc,argv); }
