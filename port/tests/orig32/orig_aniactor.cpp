#include "anipose.h"
#include "debug_draw.h"
#include "classic_locale.h"
#include "console.h"
#include "../aniactor_fixture.h"

namespace actor {
using scm32::Word;
struct Probe {
    U words[32]{};
    U vt[3]{};
    U bones[6]{};
    static U __thiscall Drop(U p,U flags) {
        Check(flags==1);
        Emit(200+Word(p+4));
        U link=p+0x44;
        Word(Word(link)+4)=Word(link+4);
        Word(Word(link+4))=Word(link);
        Word(link)=Word(link+4)=link;
        return p;
    }
    static void __thiscall Update(U p) { Emit(100+Word(p+4)); }
    static bool __thiscall First(U p) { return Word(p+8); }
    void Init(const Sample& s,U i,U actor) {
        vt[0]=P(reinterpret_cast<void*>(Drop));
        vt[1]=P(reinterpret_cast<void*>(Update));
        vt[2]=P(reinterpret_cast<void*>(First));
        words[0]=P(vt);words[1]=i;words[2]=s.First(i);
        U p=P(this);
        Call(0x713bc0,{p+0x44});
        Word(p+0x4c)=s.Priority(i);
        Word(p+0x50)=P(bones);Word(p+0x54)=P(bones+6);
        Word(p+0x70)=actor;
        Word(p+0x78)=s.Enabled(i);
        for (U j=0;j<3;++j) {
            bones[2*j]=s.Bone(i,j);
            bones[2*j+1]=0x8000+i*4+j;
        }
        Check(Call(0x713480,{0,p,bones[0]})&255);
        Check(!(Call(0x713480,{0,p,999})&255));
        Call(0x712950,{actor},{p});
    }
};

struct Original {
    static void Setup() {
        scm32::Prepare();
        Call(0x1098220);
        console32::SetupCommands();
        for (U i=0;i<2;++i) {
            Call(0x1075540+64*i);
            auto* c=console32::FindCommand(names[i]);
            Check(c);
            std::printf("%s %s\n",c->name,c->help);
        }
        U a[6]{};
        Check(Call(0x712180,{},{P(a)})==P(a));
        Check(a[0] && a[1] && !a[2] && !a[3]);
        U link[2]{P(link),P(link)};
        Call(0x712200,{P(link)});
        Call(0x712270,{},{P(a)});
    }
    static void Finish() {
        for (U i=2;i--;) {
            Call(0x10aa450+48*i);
            Check(!console32::FindCommand(names[i]));
        }
        console32::FinishCommands();
    }
    static void Execute(const char* text) { console32::ExecuteCommand(text); }
    static void Inspect(U actor) {
        U h=actor+16;
        for (U p=Word(h+4);p!=h;p=Word(p+4)) {
            U m=p-0x44;
            Emit(Word(m+4));Emit(Call(0x712010,{m}));Emit(Call(0x712020,{m})&255);
            for (U b=Word(m+0x50);b!=Word(m+0x54);b+=8) Emit(Word(b+4)&65535);
        }
        std::putchar('/');
    }
    static void Draw(U actor,bool direct) {
        debugdraw::Queue q{};
        if (direct) Call(0x712500,{},{actor,P(&q)});
        else Call(0x7124f0,{P(&q),actor});
        Emit(U(q.lines.end-q.lines.begin));Emit(U(q.labels.end-q.labels.begin));
        for (auto* p=q.lines.begin;p!=q.lines.end;++p) scmtest::Words(p,32);
        for (auto* p=q.labels.begin;p!=q.labels.end;++p) {
            scmtest::Words(&p->origin,12);
            Emit(p->height);Emit(p->color);
            std::printf("%s,",p->text.c_str());
        }
        Call(0x457e00,{0,0,0,0,P(&q)});
        std::free(q.lines.begin);std::free(q.labels.begin);
    }
    static void Test(const Sample& s) {
        scm32::Resource mesh;
        Check(mesh.Load("skeleton.scm"));
        {
            pose32::Pose source(mesh,s.scale);
            U storage[6]{},a=P(storage);
            Call(0x712180,{},{a});
            U previous=storage[0];
            Call(0x5ee3f0,{0,previous},{source.p});
            Call(0x7123d0,{0,a});
            Check(storage[2]==previous && storage[0]!=previous);
            U other[6]{};
            Call(0x712220,{0,a,a+8},{P(other)});
            Check(Word(other[1]+4)==2 && Word(other[3]+4)==2);
            Call(0x712360,{a+8,0,0,0,P(other)},{a});
            Check(other[0]==storage[2] && other[2]==storage[0]);
            Call(0x712360,{a+8,0,0,0,P(other)},{a});
            Call(0x712270,{},{P(other)});
            Check(Word(storage[1]+4)==1 && Word(storage[3]+4)==1);
            Probe probes[num];
            for (U i=0;i<num;++i) probes[i].Init(s,i,a);
            Inspect(a);
            Call(0x7127b0,{a,0,0,0,U(s.Index())},{0});
            Inspect(a);
            Call(0x712830,{a},{P(s.Pattern()),0});
            Inspect(a);
            Call(0x7127b0,{a,0,0,0,U(s.Index())},{1});
            Call(0x712830,{a},{P("joint_2"),1});
            Inspect(a);
            Call(0x712460,{0,0,0,0,0,a},{P(s.world)});
            Draw(a,s.k&4);
            Call(0x712910,{0,a,0,0,P(probes+s.k%num)});
            Call(0x712910,{0,a});
            Inspect(a);
            Call(0x712870,{a},{U(s.Index())});
            Inspect(a);
            Call(0x7128c0,{a},{P(s.Pattern())});
            Inspect(a);
            Call(0x712270,{},{a});
        }
        mesh.Drop();
    }
};
} // namespace actor
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return actor::Run<actor::Original>(argc,argv);
}
