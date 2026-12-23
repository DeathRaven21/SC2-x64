#include "frontend_scene.h"
#include "../challengepanel_fixture.h"

namespace challengepanel {
using frontend32::Word;
using frontend32::Byte;
constexpr U prompt=0x18f41b0;
constexpr U handlers[]{0xbec500,0xbec5a0};
static frontend32::Scene scene;
static frontend32::Control items[Count];
static std::string values[Count];
static U cleanup,bound,tick,driver[2],vtable[23],session[0x500/4]{};
static U __cdecl AtExit(U f) { cleanup=f;return 0; }
static U __stdcall Load(const char* key,const char* name) {
    Check(!std::strcmp(key,"challenge") && !std::strcmp(key,name));return scene.Address();
}
static void __stdcall Remove(const char* key) { Check(!std::strcmp(key,"challenge") && !bound && !tick); }
static void Bind(const char* name,U cb) {
    U i=cb==handlers[0]?0:1;
    Check(handlers[i]==cb && !std::strcmp(actions[i],name));bound|=1u<<i;
}
static void __fastcall Drop(U,const char* key) {
    U i=!std::strcmp(actions[0],key)?0:1;
    Check(!std::strcmp(actions[i],key));bound&=~(1u<<i);
}
static void __cdecl Hide(U p) { Check(p==scene.Address());std::printf("-"); }
static void __cdecl Show(U p) { Check(p==scene.Address());std::printf("+"); }
static void __stdcall SetText(U item,stats32::Text* text,U a,U b) {
    Check(!a && !b);
    for (U i=0;i<Count;++i) if (item==items[i].Address()) {
        values[i]=text->c_str();
        return;
    }
    std::abort();
}
static U __fastcall AvatarLookup(U* h,U* w,U,U,U low,U high) {
    std::printf("A%x_%x ",high,low);*h=4;*w=2;return low&1;
}
static void __fastcall Pixels(U width,U,U item,U height,U,U,U,U) {
    Check(item==items[Avatar].Address() && width==2 && height==4);
}
static void Refresh(U) {}
static void __stdcall Register(U callback) { Check(!tick && callback==0xbec200);tick=callback; }
static void __stdcall Unregister(U callback) { Check(callback==0xbec200);tick=0; }
static void Pause() { std::printf("P"); }
static void Resume() { std::printf("R"); }
static U __thiscall Respond(U owner,U* out,U accept) {
    Check(owner==P(driver) && accept<=1);std::printf("B%u",accept);*out=17;return P(out);
}
template<class F> static void Hook(U a,F f) { HookJump(a,reinterpret_cast<void*>(f)); }
static void Prepare() {
    frontend32::Prepare();frontend32::registration=Bind;frontend32::refresh=Refresh;
    frontend32::localize=Localize;
    Hook(0xefdfec,AtExit);Hook(0xb26ad0,Load);Hook(0xb26c20,Remove);Hook(0xb27250,Drop);
    Hook(0xb1b3d0,SetText);Hook(0xb06390,AvatarLookup);Hook(0xb18110,Pixels);
    Hook(0xb27530,Register);Hook(0xb275d0,Unregister);
    Hook(0xa89bf0,Pause);Hook(0xa89ca0,Resume);Hook(0xf21edc,stats32::Format);
    Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
    Word(0x18f0698)=P(driver);driver[0]=P(vtable);vtable[0x54/4]=P(reinterpret_cast<void*>(Respond));
    for (U i=0;i<Count;++i) items[i].Init(names[i]);
}
struct Original {
    Trial t;
    void Begin() {
        scene.Reset(t.Visible(),t.Active());
        for (U i=0;i<Count;++i) {
            values[i].clear();items[i].Flag(0x78)=items[i].Flag(0x9d)=1;
            scene.Add(items[i]);
        }
        Byte(0x18ca540)=t.Controller();
        Word(0x18ca63c)=t.Session()?P(session):0;
        session[0x494/4]=4;session[0x49c/4]=t.Rounds();
        Call(0x1091190);
        Check(cleanup==0x10bfe70 && !Word(prompt) && !Byte(prompt+32) && !Byte(prompt+33));
        if (!t.Lazy()) Call(0xbebcb0,{0,0,0,0,prompt});
    }
    void Show(bool value,const char* name,Id id) {
        U ptr=0;
        if (*name) {
            U size=U(std::strlen(name))+1;
            ptr=Call(0xefe00e,{},{size});
            std::memcpy(reinterpret_cast<void*>(ptr),name,size);
        }
        Call(0xbebe10,{0,prompt},{U(value),ptr,U(id),U(id>>32)});
        Check(Byte(prompt+33) && bound==(t.Controller()?0u:3u));
        if (!t.Controller()) for (U i=0;i<Count;++i)
            Check(Word(prompt+4+4*i)==items[i].Address());
    }
    void Report() {
        auto read=[](U a){float f;std::memcpy(&f,reinterpret_cast<void*>(a),4);return f;};
        Check(bool(tick)==bool(Byte(prompt+32)));
        State(Byte(prompt+32),scene.Visible(),items[Accept].Flag(0x9d),items[Reject].Flag(0x9d),
              items[Avatar].Flag(0x78),read(prompt+36),read(prompt+40),values[Name],
              values[Current],values[Next],values[RejectLabel]);
    }
    void Step(float seconds) { if (tick) Call(tick,{},{Bits(seconds)}); }
    void Choose(bool yes) {
        U event[20]{};auto i=yes?0u:1u;
        Check(frontend32::Dispatch(handlers[i],items[i],event,"matchmaking challenge"));
    }
    void Clear() { session[0x494/4]=0; }
    void Reopen() { session[0x494/4]=4;session[0x49c/4]=1; }
    void End() {
        Call(0xbec4c0,{0,0,0,0,prompt});
        Check(!bound && !tick && !Word(prompt) && !Byte(prompt+33));Call(cleanup);
    }
};
} // namespace challengepanel

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    challengepanel::Prepare();
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        challengepanel::Trial t{unsigned(i)};
        challengepanel::Original test{t};challengepanel::Exercise(test,t);
    }
}
