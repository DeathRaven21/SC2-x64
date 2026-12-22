#include "script_state.h"
#include "bvser.h"
#include "statvalues.h"
#include "../userframesync_fixture.h"

namespace userframesync {
using bvser32::Word;
static auto& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U New(U size) {
    U p=Call(0xefe00e,{},{size});
    Check(p!=0);
    std::memset(reinterpret_cast<void*>(p),0,size);
    return p;
}
static void Message(const char* fmt,const char* value) {
    Check(!std::strcmp(fmt,"%s"));
    std::printf("M%s ",value);
}
static void __stdcall Desync(int tick,U,U list,U end,U) {
    std::printf("D%d/",tick);
    for (U item=list;item<end;item+=28) {
        std::printf("%s/",reinterpret_cast<stats32::Text*>(item)->c_str());
        Call(0x4034a0,{0,item});
    }
    Call(0xbbc8a0,{},{list});
}
static void __stdcall Eliminated(U,U root,U size) {
    Check(!size);Call(0xbbc8a0,{},{root});Mark('L');
}
static void __stdcall Victory(U,U root,U size) {
    Check(!size);Call(0xbbc8a0,{},{root});Mark('V');
}
static void __thiscall RequestStart(U,U* r) { Request('R',int(r[0]),r[1],r[2],r[3]); }
static void __thiscall RequestEnd(U,U* r) { Request('T',int(r[0]),r[1],r[2],r[3]); }
static void __thiscall EndManager(U) { Mark('m'); }
static void __thiscall Skip(U) { Mark('S'); }
static void __thiscall Add(U,U) { Mark('A'); }
static void __thiscall Beat(U) { Mark('B'); }
static void __thiscall Exit(U) { Mark('X'); }
static U __thiscall Driver(U,U out) { Mark('d');Word(out)=0;return out; }
static void __cdecl GameOver() { Mark('G'); }
static void __cdecl Update() { Mark('U'); }
static void __stdcall Select(U,U,U clear) { Check(clear==1);Mark('F'); }
static void __stdcall Empty(U) {}
static void __stdcall Empty2(U,U) {}
static U __stdcall FindCamera(U,U) { return 0; }
static void __cdecl Noop() {}
static U __cdecl Cameras(U out) { std::memset(reinterpret_cast<void*>(out),0,16);return out; }
static void __thiscall Ignore(U) {}
static void __thiscall IgnoreOne(U,U) {}
static Case test{};
static bool __cdecl Option(const char* name,U) {
    if (!std::strcmp(name,"/exitongameover")) return test.Exit();
    Check(!std::strcmp(name,"/restartongameover"));
    return test.Restart();
}

struct Original {
    script32::State vm;
    U data[0x580/4]{},s=P(data),world[16]{},terrain[51]{},vt=P(terrain);
    U tree[7]{},owners[0x2a0/4]{},manager[30]{},driver[20]{},dv=P(driver);
    U particles[10]{},sound[3]{},controller[7]{},cv=P(controller),app[18]{},av=P(app);
    U score[0x258/4]{},sources[4][9]{},stats[0xa8/4]{},fake[4]{};
    explicit Original(Case q) {
        Check(!vm.Run(init));
        Word(s+0x28)=P(vm.wrapper);
        Word(s+0x34)=P(world);
        Word(s+0x38)=q.CanRestart();
        Word(s+0x498)=Word(s+0x4a0)=0xff;                                    // 0xa88666
        Word(s+0x49c)=1;
        Word(s+0x4c0)=Word(s+0x4c4)=~0u;
        world[13]=P(&vt);
        terrain[0xc8/4]=P(reinterpret_cast<void*>(IgnoreOne));
        tree[0]=tree[1]=tree[2]=P(tree);
        Byte(P(tree)+0x19)=1;
        for (U off:{0x44cu,0x458u,0x4d0u}) Word(s+off)=P(tree);
        Word(0x18ca630)=q.OriginalPhase();
        Word(0x18ca63c)=s;
        Word(0x18f2088)=q.HasManager()?P(owners):0;
        owners[0]=P(manager);
        Byte(P(owners)+0x299)=q.CanFinish();
        manager[28]=P(reinterpret_cast<void*>(RequestStart));
        manager[29]=P(reinterpret_cast<void*>(RequestEnd));
        sound[1]=P(reinterpret_cast<void*>(IgnoreOne));
        sound[2]=P(reinterpret_cast<void*>(Ignore));
        Word(0x18f0c20)=P(sound);
        particles[9]=P(reinterpret_cast<void*>(Skip));
        particles[4]=P(reinterpret_cast<void*>(Add));
        Word(0x18cd430)=P(particles);
        driver[19]=P(reinterpret_cast<void*>(Driver));
        Word(0x18f0698)=P(&dv);
        controller[6]=P(reinterpret_cast<void*>(Beat));
        Word(0x18ca5d0)=q.HasController()?P(&cv):0;
        app[17]=P(reinterpret_cast<void*>(Exit));
        Word(0x157841c)=P(&av);
        Word(0x18f9578)=P(stats);
        Check(Call(0x892150,{},{P(score)})==P(score));
        Word(s+0x56c)=score[0x1f4/4];
        Word(s+0x4ac)=P(sources);
        for (U i=0;i<4;++i)
            stats32::Init(*reinterpret_cast<stats32::Text*>(sources[i]+1),
                          i==2?"the second long source":("src"+std::to_string(i)).c_str());
    }
    ~Original() {
        for (U a:{0x18ca63cu,0x18f2088u,0x18f0c20u,0x18cd430u,0x18f0698u,0x18ca5d0u,0x157841cu,0x18f9578u})
            Word(a)=0;
        Call(0x86ea00,{},{P(score)});
        for (auto& source:sources) Call(0x4034a0,{0,P(source+1)});
    }
    static void Prepare() {
        auto hook=[](U a,auto f) { HookJump(a,reinterpret_cast<void*>(f)); };
        hook(0x5190e0,Noop);hook(0x5191a0,Empty);
        hook(0x9c12a0,Noop);hook(0x9c11a0,FindCamera);hook(0x9c1480,Cameras);
        hook(0x9cf3f0,Empty);hook(0x9cff10,Empty);hook(0x9cffd0,Empty);
        hook(0xaa86f0,Empty2);hook(0xad1c80,Empty2);hook(0xaa87c0,Empty2);
        hook(0x534de0,Empty2);hook(0xa8c3f0,Select);
        hook(0x420b30,Message);hook(0xaf10a0,Desync);
        hook(0xad7fe0,EndManager);hook(0xa3bdf0,GameOver);hook(0x41f790,Option);
        hook(0xb267e0,Update);hook(0xaf09a0,Eliminated);hook(0xaf08b0,Victory);
    }
    void Apply(Case q) {
        test=q;
        auto text=q.Chunk();
        Check(!vm.Run(text.c_str()));
        U f=New(0x258),stream=New(60);
        Check(Call(0x892150,{},{f})==f);
        Call(0xb81f30,{0,32},{stream});
        Word(f+16)=stream;
        U value[5]{};
        Call(0x46f8c0,{},{vm.Get(),P("out")});
        Call(0x46f450,{0,P(value)},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        Check(Call(0x509cb0,{},{P(value),stream})&255);
        Call(0x422870,{0,P(value)});
        Word(f)=q.Beat();Word(f+4)=q.Focus();Word(f+8)=U(q.Tick());Byte(f+12)=q.Complete();
        Word(f+0x1ec)=q.Paused()?1:~0u;
        Byte(f+0x1fc)=q.step==4;Byte(f+0x1fd)=q.Elimination();Byte(f+0x1fe)=q.Victory();
        Byte(f+0x1ff)=q.Stopped();Byte(f+0x200)=q.Fog();
        Word(f+0x204)=U(q.State());Word(f+0x208)=q.Source();Word(f+0x20c)=q.Rounds();
        Word(f+0x210)=q.Target();Byte(f+0x214)=q.Bets();
        if (q.Particles()) Word(f+0x144)=P(fake);
        if (q.Message()) {
            auto p=New(28);
            Word(f+0x22c)=p;Word(f+0x230)=Word(f+0x234)=p+28;
            stats32::Init(*reinterpret_cast<stats32::Text*>(p),q.Text());
        }
        if (q.Losses()) {
            U p=New(40*q.Losses());
            Word(f+0x1e0)=p;Word(f+0x1e4)=Word(f+0x1e8)=p+40*q.Losses();
            for (U i=0;i<q.Losses();++i) Word(p+i*40+4)=q.LostSource(i);
        }
        Call(0xa89f20,{},{s,f});
        Request('=',int(Word(s+0x494)),Word(s+0x498),Word(s+0x49c),Word(s+0x4a0));
        std::printf("%d/%u/%u/%u/%u/%u/%u/%u/%u/%u ",int(Word(s+0x474)),Byte(s+0x478),
                    Word(s+0x4c0),Word(s+0x4c4),Byte(s+0x4c8),Byte(s+0x4a4),Byte(s+0x480),
                    Byte(0x15268bb),Word(0x18ca630),U(vm.Top()));
        if (vm.Top()) Call(0x426690,{},{vm.Get(),1});
        Call(0x46f8c0,{},{vm.Get(),P("seen")});
        std::printf("%u",Word(Word(vm.Get()+0x20)-4));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace userframesync
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    userframesync::Original::Prepare();
    return userframesync::Run<userframesync::Original>(argc,argv);
}
