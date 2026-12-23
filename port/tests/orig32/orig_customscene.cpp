#include "frontend_scene.h"
#include "script_state.h"
#include "../customscene_fixture.h"

namespace customscene {
using frontend32::Word;
constexpr U actions=0x18f2450;
static frontend32::Scene scene;
static bool loaded;
static U cleanup;
static int __cdecl RegisterCleanup(U address) { cleanup=address;return 0; }
static void __cdecl Resource() {}
static U __stdcall Open(const char* alias,const char* path) {
    Opened(alias,path);
    return loaded?scene.Address():0;
}
static void __stdcall Remove(const char* alias) { Removed(alias); }
static void __cdecl Show(U p) { Check(p==scene.Address());Transition(true); }
static void __cdecl Hide(U p) { Check(p==scene.Address());Transition(false); }
struct Original {
    script32::State vm,game;
    U session[16]{};
    Original() {
        Call(0x1066560);
        Call(0x1090920);
        U f=Word(0x1528298);
        Check(f==0x18f3a28 && Word(f+20)==0xbdf7f0 && !Word(f+24));
        std::printf("%s %s %s\n",reinterpret_cast<const char*>(Word(f+4)),
                    reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        HookJump(0xf21edc,reinterpret_cast<void*>(stats32::Format));
        HookJump(0x47b920,reinterpret_cast<void*>(Resource));
        HookJump(0xb26ad0,reinterpret_cast<void*>(Open));
        HookJump(0xb26c20,reinterpret_cast<void*>(Remove));
        HookJump(0xefdfec,reinterpret_cast<void*>(RegisterCleanup));
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
        Word(0x1937314)=1;
        session[0x28/4]=P(game.wrapper);
        Word(0x18ca63c)=P(session);
        Call(0xb2c7d0,{0,0,0,0,actions});
        Check(!game.Run(script));
    }
    ~Original() {
        Call(0xb25d70,{actions});
        Word(0x18ca63c)=0;
    }
    void Start() {
        cleanup=0;
        Call(0x1090900);
        Check(cleanup==0x10bfc90 && !Word(0x18f3a08) && !Word(0x18f3a20) && Word(0x18f3a24)==15);
        Check(!game.Run("result=''"));
    }
    void Load(Trial t) {
        scene.Reset(t.Visible(),t.Active());
        loaded=t.Loaded();
        Check(!vm.Run(t.Calls().c_str()) && !vm.Top());
    }
    void SetVisible(bool show) { Call(0xbdf5f0,{0,U(show)}); }
    bool Close() {
        U widget[32]{},event[16]{};
        return Call(0xb27300,{0,0,P("Close"),0,0,P("scene close from an attached action")},
                    {P(widget),P(event)})&255;
    }
    void Inspect() {
        State(Word(0x18f3a08)!=0,scene.Visible(),scene.Active(),
              reinterpret_cast<stats32::Text*>(0x18f3a0c)->c_str(),Word(actions+8));
    }
    void Stop() {
        Call(0xbdf5c0);
        Check(!Word(actions+8) && !game.Top());
        Call(0x46f8c0,{},{game.Get(),P("result")});
        std::printf(" game %s",reinterpret_cast<char*>(Call(0x41b060,{},{game.Get(),U(-1)})));
        Call(0x426690,{},{game.Get(),1});
        Call(cleanup);
        Check(!Word(0x18f3a20) && Word(0x18f3a24)==15);
    }
};
} // namespace customscene

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return customscene::Run<customscene::Original>(argc,argv);
}
