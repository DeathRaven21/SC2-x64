#include "MovieSystem.h"
#include "ScriptState.h"
#include "moviecodec_native.h"
#include "movieduration_fixture.h"
extern "C" {
#include <lua.h>
}

namespace duration {
using namespace Moho;
struct Decoder : movie64::Decoder {
    bool initial=true;
    ~Decoder() override { Release(); }
    void SetFile(const char* path) override { Open(path); }
    void Stop() override { duration::Stop(); }
    unsigned Status() const override { return duration::Status(); }
    void Pump() override { if (!initial) duration::Pump(); }
    int Decode() override { if (!initial) duration::Decode(); return 0; }
    int Info(MovieInfo& info) override {
        if (initial) initial=false;
        else { Header(); info={Tracks(),0,0,Rate(),Frames()}; }
        return 1;
    }
};
struct Provider : movie64::Host {
    std::unique_ptr<MovieCodec> Create(MovieFile&,MovieSystemTimer&,MovieSound&) override {
        return std::make_unique<Decoder>();
    }
};
struct Native {
    Provider provider;
    MovieSystem system;
    LuaInitGroups groups;
    MovieDurationBinding duration{groups,&system};
    ScriptState vm;
    Native() {
        system.runtime.files=&provider.queue;
        system.resolve=Resolve;
        auto* form=groups.core.First();
        Check(form && !std::strcmp(form->Name(),"GetMovieDuration") && !std::strcmp(form->Help(),"GetMovieDuration(localFileName)"));
        groups.core.Apply(vm.Get());
    }
    void Enable(bool enabled) {
        if (enabled && !system.runtime.Active()) system.runtime.Initialize(provider);
        else if (!enabled) system.runtime.Shutdown();
    }
    float Run(const char* script) {
        Check(!vm.Run(script,"@duration"));
        lua_getglobal(vm.Get(),"result");
        Check(lua_isnumber(vm.Get(),-1));
        float n=float(lua_tonumber(vm.Get(),-1));
        lua_pop(vm.Get(),1);
        return n;
    }
};
} // namespace duration
int main(int argc,char** argv) { return duration::Run<duration::Native>(argc,argv); }
