#include "eyefinity_fixture.h"
#include "../src/moho/CommandLine.h"
#include "gpg/Log.h"
namespace monitors {
struct Native : Moho::DisplayDriver, gpg::LogTarget {
    Eyefinity state{this};
    Native() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int,const std::string& s,const std::vector<std::string>&,int) override {
        std::printf("[%s]",s.c_str());
    }
    bool DisplayFlags(unsigned i,unsigned& flags) override { return Flags(i,flags); }
    Module Load(const wchar_t* name) override { return LoadDriver(name); }
    Entry Lookup(Module m,const char* name) override { return LookupDriver(m,name); }
    void Unload(Module m) override { UnloadDriver(m); }
    void Init(const char** args) {
        state.Initialize(Moho::CommandLine(2,args));
        Check(!controllers && !openModules);
    }
    void Print() {
        int width,height;
        state.MainSize(width,height);
        Show(state.Enabled(),state.Supported(),state.Index(),state.Count(),state.Grid(),
             state.Panels().data(),state.MainX(),state.MainY(),width,height);
    }
    void Reset() { state.Reset(); }
};
} // namespace monitors
int main(int argc,char** argv) {
    using namespace monitors;
    int result=Run<Native>(argc>1 ? std::atoi(argv[1]) : 1024);
    // Broken driver tables would index one past the array in x86.
    primary=0; framed=true; rows=1; cols=total=3; rotation=0;
    for (issue=-1;issue>=-2;--issue) {
        Native vm;
        EyefinityGrid g{};
        int n=0;
        std::vector<EyefinityPanel> panels;
        Check(!vm.state.Query(0,g,n,panels) && !n && !g.enabled && panels.empty());
        Check(!controllers && !openModules);
    }
    return result;
}
