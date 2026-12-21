#include "../src/moho/SimResources.h"
#include "../src/moho/LuaBinder.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Log.h"
#include "depositlua_fixture.h"
namespace depositslua {
using namespace Moho;
struct Native final : gpg::LogTarget {
    CSimResources resources;
    ScriptState vm;
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        std::printf("%d %s\n",category,text.c_str());
    }
    Native() {
        LuaInitGroups groups;
        CScrLuaBinder binding(groups.sim,resources.Binding(),"<global>",nullptr,
                             static_cast<ISimResources*>(&resources));
        groups.sim.Apply(vm.Get());
        std::printf("%s %s %s\n",binding.Category(),binding.Name(),binding.Help());
        gpg::GetLogBuffer()->AddTarget(this);
    }
    ~Native() { gpg::GetLogBuffer()->RemoveTarget(this); }
    void Run(const std::string& s) {
        if (vm.Run(s,"@fixture") || LuaStack(vm.Get()).Top()) {
            std::fprintf(stderr,"deposit Lua failed in %s\n",s.c_str());
            std::abort();
        }
    }
    void Show(U n) {
        if (resources.Deposits().size()!=n+1) std::abort();
        auto& d=resources.Deposits()[n];
        auto& a=d.area;
        std::printf("%d %d %d %d %d\n",a.x0,a.y0,a.x1,a.y1,d.type);
    }
};
}
int main(int argc,char** argv) {
    return depositslua::Run<depositslua::Native>(argc,argv);
}
