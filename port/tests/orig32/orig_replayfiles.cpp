#include "frontend_scene.h"
#include "../replayfiles_fixture.h"

namespace replayfiles {
using frontend32::Word;
using frontend32::Byte;
using Text=stats32::Text;
static Trial trial{};
static void __cdecl Enumerate(U kind,Text* a,Text* b,U index) {
    Check(kind==1 && !a->size && !b->size);
    trial.Enumerate([&](const char* owner,const char* name) {
        Text profile{},file{};
        stats32::Init(profile,owner);
        stats32::Init(file,name);
        U names=Call(0xacd400,{0,P(&profile)},{index});
        Call(0x414940,{names},{P(&file)});
        stats32::Take(file);
        stats32::Take(profile);
    });
}
static U __thiscall Root(Text* out) { stats32::Init(*out,trial.Root());return P(out); }
static U __cdecl Profile(Text* out) { stats32::Init(*out,trial.Profile());return P(out); }
extern "C" __attribute__((used)) U __cdecl ReplaySuffix(Text* out) {
    stats32::Init(*out,trial.Suffix());
    return P(out);
}
static __attribute__((naked)) void Extension() {
    asm volatile("pushl %eax;call _ReplaySuffix;addl $4,%esp;ret");
}
static U __thiscall Account(U* out,U self) {
    Check(self==Word(0x18f207c) && trial.SignedIn());
    // The original owns and releases the transferred character buffer.
    Text id{};
    stats32::Init(id,trial.Account());
    Check(id.capacity>=16);
    *out=P(id.c_str());
    return P(out);
}
static void Prepare() {
    bvser32::Redirect();
    HookJump(0xacc2c0,reinterpret_cast<void*>(Enumerate));
    HookJump(0xacc050,reinterpret_cast<void*>(Root));
    HookJump(0xacc100,reinterpret_cast<void*>(Extension));
    HookJump(0xac7a30,reinterpret_cast<void*>(Profile));
    HookJump(0xb03040,reinterpret_cast<void*>(Account));
}
struct Original {
    U owner[0x360/4]{};
    explicit Original(Trial t) {
        trial=t;
        Word(0x18f207c)=t.i%5?P(owner):0;
        Byte(P(owner)+0x359)=t.SignedIn();
    }
    ~Original() { Word(0x18f207c)=0; }
    void Refresh() {
        frontend32::Scene scene;
        scene.Reset(true,true);
        frontend32::Control list;
        list.Init("lb_manager");
        scene.Add(list);
        Text strings[80]{};
        stats32::Init(strings[0],"previous");
        auto data=list.data;
        data[0xc4/4]=P(strings);
        data[0xc8/4]=P(strings+1);
        data[0xcc/4]=P(strings+80);
        data[0xd0/4]=0;
        data[0xd4/4]=4;
        data[0xd8/4]=3;
        U panel=scene.Address();
        Call(0xc8af60,{},{P(&panel)});
        Check(data[0xd0/4]==~0u && !data[0xd8/4] && data[0xd4/4]==4);
        Check(data[0xc4/4]==P(strings) && data[0xc8/4]<=P(strings+80));
        for (U i=0;P(strings+i)<data[0xc8/4];++i) std::printf(" (%s)",stats32::Take(strings[i]).c_str());
    }
    std::string Path(bool profileOnly) {
        Text name{},result{};
        stats32::Init(name,trial.Name());
        U w[7];
        std::memcpy(w,&name,sizeof w);
        Check(Call(0xc8b5f0,{},{P(&result),w[0],w[1],w[2],w[3],w[4],w[5],w[6],profileOnly})==P(&result));
        return stats32::Take(result);
    }
};
} // namespace replayfiles
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    replayfiles::Prepare();
    return replayfiles::Run<replayfiles::Original>(argc,argv);
}
