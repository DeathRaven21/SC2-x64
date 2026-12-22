#include "anipose.h"
#include "console.h"
#include "classic_locale.h"
#include "../skeldump_fixture.h"

namespace skeldump {
using bvser32::Word;
static void __cdecl Capture(const char* fmt,...) {
    char text[1024]{};
    va_list args;
    va_start(args,fmt);
    _vsnprintf(text,sizeof(text)-1,fmt,args);
    va_end(args);
    Log(text);
}
struct Trees32 {
    U map[3]{};
    Trees32() { Check(Call(0x9ca370,{0,0,0,0,P(map)})==P(map)); }
    ~Trees32() { Call(0x9ca130,{P(map)});Check(!map[1] && !map[2]); }
    U Set(U key) { return Call(0x9ca3a0,{0,P(map)},{P(&key)}); }
    void Add(U key,U child) {
        U out[2]{};
        Call(0x9ca280,{Set(key)},{P(out),P(&child)});
        Check(Word(out[0]+12)==child);
        std::printf("%u",out[1]&255);
    }
    static U Advance(U p,U n,U fn) {
        for (U i=0;i<n;++i) Call(fn,{0,0,P(&p)});
        return p;
    }
    static void Cut(U t,U x,U y,bool keyed) {
        U n=Word(t+8),f=x%(n+1),l=f+y%(n-f+1),out=0;
        U first=Word(Word(t+4)),step=keyed?0x9cc310:0x9ca9b0;
        U last=Advance(first,l,step);
        Call(keyed?0x9cb500:0x9cbaf0,{0,0,0,0,t,P(&out)},{Advance(first,f,step),last});
        Check(out==last);
        U head=Word(t+4);
        std::printf(" %u",Word(t+8));
        for (U p=Word(head);p!=head;p=Advance(p,1,step)) {
            std::printf("/%u",Word(p+12));
            if (keyed) std::printf("~%u",Word(p+24));
        }
    }
    void Copy(U x,U y) {
        U src=Set(0),pair[4]{};
        Check(Call(0x9cb1c0,{},{P(pair+1),src})==P(pair+1));
        Cut(P(pair+1),x,y,false);
        if (x&1) Call(0x9ca540,{P(pair+1)});
        else Call(0x9ca570,{P(pair)});
        Check(!pair[2] && !pair[3]);
    }
    void Trim(U x,U y) { Cut(P(map),x,y,true); }
};
struct Original {
    void Trees(U i) { Trees32 tree;TreeCase(i,tree); }
    U view[0x600/4]{};
    console32::Handler handler{0,[](U,const char* text){Message(text);}};
    Original() {
        Word(0x18ca63c)=P(view);
        Call(0x1088230);
        auto* cmd=console32::FindCommand(name);
        Check(cmd);
        std::printf("%s %s\n",cmd->name,cmd->help);
        handler.Add();
    }
    ~Original() {
        handler.Remove();
        Call(0x10ba5f0);
        Check(!console32::FindCommand(name));
        Word(0x18ca63c)=0;
    }
    static void Expire(U* e) {
        while (e[2]) {
            U link=e[2];
            e[2]=Word(link+4);
            Word(link)=Word(link+4)=0;
        }
    }
    void Test(const Plan& p) {
        scm32::Resource mesh;
        Check(mesh.Load("test.scm"));
        {
            pose32::Pose pose(mesh,1.f),empty;
            U units[4][0x720/4]{};
            U selected=P(view)+0x4cc;
            Call(0x9c5d40,{0,0,0,0,selected});
            for (U j=0;j<4;++j) {
                auto* e=units[j];
                e[0]=j==3?0x139f18c:0x13a094c;
                e[0x1a8/4]=40-j;
                e[0x24/4]=empty.p;
                e[0x1c/4+2*((p.poses>>j)&1)]=pose.p;
                if (p.active&(1u<<j)) {
                    U out[3]{};
                    Call(0x9c5d70,{0,0,0,0,P(out)},{selected,P(e)});
                }
                if (p.expired&(1u<<j)) {
                    Expire(e);
                }
            }
            console32::ExecuteCommand("ani_dumpskeleton ignored");
            std::printf(" live %u",Word(selected+8));
            U filtered[3]{},it[2]{};
            Call(0x9ca190,{0,P(filtered)});
            Call(0xa8c2a0,{},{P(view),P(filtered)});
            for (U j=0;j<3;++j) if (scmtest::trial&(1u<<j)) {
                Expire(units[j]);
            }
            U id=0;
            if (!(Call(0x9ca1f0,{P(filtered)})&255)) {
                Call(0x9ca1c0,{P(filtered)},{P(it)});
                id=Word(Call(0x9ca510,{P(it)})+0x1a8);
            }
            std::printf(" first %u ",id);
            Call(0x9ca220,{P(filtered)});
            Call(0x9c5e30,{selected});
            for (auto& u:units) Check(!u[2]);
        }
        mesh.Drop();
    }
};
} // namespace skeldump

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    scm32::Prepare();
    Call(0x106af80);Call(0x106af60);
    console32::SetupCommands();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skeldump::Capture));
    int result=skeldump::Run<skeldump::Original>(argc,argv);
    console32::FinishCommands();
    return result;
}
