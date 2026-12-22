#include "transmission_fixture.h"
#include <algorithm>
#include "scenemovie_native.h"
#include "../src/moho/TransmissionHud.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace transmission {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    Case c;
    LuaInitGroups groups;
    ScriptState vm;
    scenemovie::Sample sample;
    MauiMovieHost movies{nullptr,[this]{return std::make_unique<scenemovie::Player>(sample);}};
    Element widgets[4];
    Scene scene;
    TransmissionHost host;
    TransmissionHud hud{host};
    std::function<void()> work;
    bool ready=false;
    explicit Native(Case current):c(current),sample(c.n) {
        scene.visible=c.Initial();
        scene.active=c.Active();
        for (int i=0;i<(c.HasMovie()?4:3);++i) {
            auto& e=widgets[i];
            e.name=controls[i];
            e.rect.y1=c.Height();
            e.style.movieLoop=c.Loop();
            scene.AddLayer(e);
        }
        host.lua=vm.Get();
        host.controller=c.Controller();
        host.movies=&movies;
        host.load=[&](const char* alias,const char* name){ Load(alias,name);return &scene; };
        host.remove=Remove;
        host.transitions.show=[](Scene&){ Visible(true); };
        host.transitions.hide=[](Scene&){ Visible(false); };
        host.layout=[](Element& e,SceneLabel& label) {
            label.lines.resize(Lines(e.style.text));
            label.height=8;
        };
        host.preload=Preload;
        host.evict=Evict;
        host.start=[this](auto run) {
            work=std::move(run);
            ready=false;
            return [this]{return ready;};
        };
        host.acquire=[this](const char* name,SoundHandle&){ Acquire(name);return c.HasVoice(); };
        host.play=[](SoundHandle&) { Play(); };
        hud.Register(groups);
        if (!c.n) for (auto* f=groups.user.First();f;f=f->Next())
            std::printf(" %s %s %s",f->Name(),f->Category(),f->Help());
        if (c.n&1) hud.Register(vm.Get());
        else groups.user.Apply(vm.Get());
    }
    static void Filter(const char* input,U n,char value,char* out,U& found,U& copied) {
        found=U(std::find(input,input+n,value)-input);
        copied=U(std::remove_copy(input,input+n,out,value)-out);
    }
    void Run(const std::string& code) {
        if (vm.Run(code.c_str(),"@transmission")) {
            std::fprintf(stderr,"%s",lua_tostring(vm.Get(),-1));
            std::abort();
        }
        Check(!lua_gettop(vm.Get()));
    }
    void Init() { Check(hud.Initialize() && hud.head); }
    void Show(bool flag) { hud.SetVisible(flag); }
    void Tick(float delta) { hud.Tick(delta); }
    void Finish() {
        if (hud.Pending()) { work();ready=true; }
    }
    void Inspect() {
        transmission::Inspect(scene.visible,hud.visible,hud.Pending(),Bits(hud.remaining),hud.option,
            hud.name->style.text.c_str(),hud.dialog->style.text.c_str(),hud.text.scrolling,
            Bits(hud.text.speed),hud.Path().c_str(),hud.movie && hud.movie->playing);
    }
    void Close() {
        hud.Shutdown();
        Check(!hud.Pending() && !hud.scene && hud.Files().empty());
    }
};
} // namespace transmission
int main(int argc,char** argv) { return transmission::Run<transmission::Native>(argc,argv); }