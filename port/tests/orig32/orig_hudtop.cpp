#include "frontend_scene.h"
#include "../hudtop_fixture.h"

namespace hudtop {
using frontend32::Word;
using frontend32::Byte;
constexpr U handlers[]{0xbe4ec0,0xbe4fe0,0xbe4f40};
constexpr U panel=0x18f3d98;
static frontend32::Scene scene;
static frontend32::Control items[Count];
static U world[0x600/4]{},mini[0x160/4]{},miniOps[10]{},viewOps[6]{},camera[1]{},cameraOps[40]{};
static U prefs[1]{},prefsOps[6]{},resources[0x60/4]{},vfs[1]{},vfsOps[6]{};
static U bound,cleanup,resize;
static int edges[4];
static bool hidden,ortho;
static std::string image;
static std::vector<std::string> queued;
static Trial plan{};
static auto& Path() { return *reinterpret_cast<stats32::Text*>(world+0x40/4); }
static U __cdecl AtExit(U f) { cleanup=f;return 0; }
static std::uint64_t __cdecl Clock() { return 0x00123456789abcd0ull; }
static U __stdcall Load(const char* alias,const char* name) {
    Check(!std::strcmp(alias,"hud") && !std::strcmp(alias,name));
    Check(bound==3);
    return scene.Address();
}
static void __stdcall Remove(const char* alias) { Check(!bound && !std::strcmp(alias,"hud")); }
static void Register(const char* name,U f) {
    for (U i=0;i<3;++i) if (handlers[i]==f) {
        Check(!std::strcmp(name,actions[i]));
        bound|=1u<<i;
        return;
    }
    std::abort();
}
static void __fastcall Drop(U,const char* name) {
    for (U i=0;i<3;++i) if (!std::strcmp(name,actions[i])) {
        bound&=~(1u<<i);
        return;
    }
    std::abort();
}
static void __cdecl Hide(U p) { Check(p==scene.Address());Mark('V',0); }
static void __cdecl Show(U p) { Check(p==scene.Address());Mark('V',1); }
static void __stdcall Menu(U show) { Check(show==1);Mark('M',show); }
static void __cdecl Research() { Mark('R',1); }
static void __stdcall Queue(stats32::Text* t) { queued.emplace_back(t->c_str()); }
static void __stdcall Set(U v,float value) {
    U off=v-P(mini);
    Check(off>=0x70 && off<=0xac && (off-0x70)%20==0);
    edges[(off-0x70)/20]=int(value);
}
static void __thiscall HideMini(void*,U yes) { hidden=bool(yes&255); }
static U __thiscall Hidden(void*) { return hidden; }
static U __thiscall Camera(void*) { return P(camera); }
static void __thiscall Ortho(void*,U yes) { ortho=bool(yes); }
static U __cdecl Prefs() { return plan.Config()?P(prefs):0; }
static int __thiscall Current(void*,stats32::Text* key,int fallback) {
    Check(!std::strcmp(key->c_str(),"profile.current") && !fallback);
    return plan.Profile();
}
static U __thiscall Enabled(void*,stats32::Text* key,U fallback) {
    Check(std::string(key->c_str())=="profile.profiles["+std::to_string(plan.Profile())+"].stratview" && !fallback);
    return plan.Maximized();
}
static void __cdecl Ready() {}
static U __thiscall Exists(void*,const char* path,U mode) {
    Check(!mode);
    std::printf("file=%s ",path);
    return plan.HasMap();
}
static void __stdcall Texture(const char* name) { image=name; }
static void __stdcall Watch(U fn) { Check(fn==0xbe5070);resize=fn; }
static void __stdcall Unwatch(U fn) { Check(fn==0xbe5070);resize=0; }
template<class F> static void Hook(U a,F f) { HookJump(a,reinterpret_cast<void*>(f)); }
struct Original {
    Original() {
        frontend32::Prepare();
        frontend32::registration=Register;
        Hook(0xefdfec,AtExit);Hook(0xb81330,Clock);
        Hook(0xb27250,Drop);Hook(0xb26ad0,Load);Hook(0xb26c20,Remove);
        Hook(0x414940,Queue);Hook(0x9804e0,Set);Hook(0xaca9b0,Prefs);Hook(0xf21edc,stats32::Format);
        Hook(0x47b920,Ready);Hook(0xb17f00,Texture);Hook(0xb27670,Watch);Hook(0xb27710,Unwatch);
        Hook(0xbe1d00,Menu);Hook(0xbfaf50,Research);
        Word(0x18ca63c)=P(world);Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
        mini[0x28/4]=P(miniOps);miniOps[7]=P(reinterpret_cast<void*>(HideMini));miniOps[8]=P(reinterpret_cast<void*>(Hidden));
        mini[0x158/4]=P(viewOps);viewOps[4]=P(reinterpret_cast<void*>(Camera));camera[0]=P(cameraOps);cameraOps[0x94/4]=P(reinterpret_cast<void*>(Ortho));
        prefs[0]=P(prefsOps);prefsOps[4]=P(reinterpret_cast<void*>(Current));prefsOps[3]=P(reinterpret_cast<void*>(Enabled));
        Word(0x18ca488)=P(resources);resources[0x58/4]=P(vfs);vfs[0]=P(vfsOps);vfsOps[5]=P(reinterpret_cast<void*>(Exists));
    }
    void Rect(bool update) {
        for (int j=0;j<4;++j) items[Map].data[2+j]=U(plan.Edge(j,update));
    }
    void Begin(Trial t) {
        plan=t;
        image.clear();queued.clear();ortho=false;hidden=t.InitiallySmall();
        Call(0x1090df0);
        Check(cleanup==0x10bfd80 && Word(panel+8)==U(Clock()) && Word(panel+12)==(Clock()>>32));
        Check(Byte(panel+16)==1 && !Call(0xbe37d0));
        U view=t.Mini()?P(mini):0;
        Call(0xbe4af0,{view});Check(Call(0xbe37d0)==view);
        Byte(0x18ca540)=t.Pad();Byte(0x18f43c5)=t.Added();
        Byte(P(world)+0x560)=t.Hidden();Byte(P(world)+0x4bc)=t.Replay();
        stats32::Init(Path(),t.Path());
        scene.Reset(t.Visible(),t.Active());
        for (U i=0;i<Count;++i) {
            auto& item=items[i];
            item.Init(names[i]);item.Flag(0x78)=1;item.data[0x74/4]=0;
            if (t.Present(i)) scene.Add(item);
        }
        Rect(false);
        Call(0xbe3880);
        Check(bound==(t.MapReady()?7u:3u) && bool(resize)==t.MapReady());
    }
    void Resize() {
        Rect(true);
        if (resize) Call(resize);
        else Call(0xbe3e20);
    }
    bool Press(U id,U key) {
        if (!(bound&(1u<<id))) return false;
        U event[20]{};event[6]=key;
        return frontend32::Dispatch(handlers[id],items[0],event,"a full-length action payload");
    }
    void Inspect() {
        U mask=0;
        for (U i=0;i<Count;++i) mask|=U(items[i].Flag(0x78))<<i;
        int empty[4]{};
        Result(scene.Visible(),Byte(panel+16),Call(0xbe37e0)&255,ortho,hidden,mask,
               items[Map].data[0x74/4]==0xbe5050,plan.MapReady()?edges:empty,image,queued);
    }
    void End() {
        Call(0xbe3eb0);
        Check(!bound && !resize && !Word(panel) && !Byte(panel+16));
        Call(0xbe3870);Call(cleanup);
        stats32::Take(Path());
    }
};
} // namespace hudtop

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    bvser32::Redirect();
    return hudtop::Run<hudtop::Original>(argc,argv);
}
