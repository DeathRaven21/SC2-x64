#include "frontend_scene.h"
#include "../researchnav_fixture.h"

namespace researchnav {
using frontend32::Byte;
using frontend32::Check;
using bvser32::Word;
static void __stdcall Closed(U value) { Check(!value);Close(); }
static U __fastcall Purchase(const stats32::Text* key,U,U source) {
    Check(Word(source+0x54)==7 && Byte(source+0x9d));
    return Buy(key->c_str());
}
static void __cdecl Cue(U,U,U tag,U a,U b,U c,U d,U len,U cap) {
    U key[]={tag,a,b,c,d,len,cap};
    Sound(reinterpret_cast<stats32::Text*>(key)->c_str());
}
static void __stdcall Refresh(U forced) {
    Check(!forced);
    if (Byte(0x18f4588)) Byte(0x18f470a)=0;
    Rebuild();
}
static void __stdcall Image(U) {}
static U __fastcall Event(U item,U,U* e) {
    Check(*e==21);
    Tab(Word(item+0x50));
    return 1;
}
struct Original {
    frontend32::Control root,e[5],group,tabs[3];
    frontend32::Scene tree;
    U defs[4][39]{},siblings[5]{},choices[3]{};
    U cues[2][18]{},head[18]{};
    explicit Original(int i) {
        tree.Reset(true,true);
        for (int j=0;j<5;++j) {
            U p=siblings[j]=e[j].Address();
            Word(p+0x54)=7;
            Word(p+0x50)=j;
            Byte(p+0x78)=1;
            Word(p+8)=U(dx[j]);Word(p+12)=U(dx[j]+24);
            Word(p+16)=U(dy[j]);Word(p+20)=U(dy[j]+24);
            if (!(i&8)) Word(p+0x40)=root.Address();
        }
        Word(root.Address()+0x28)=P(siblings);
        Word(root.Address()+0x2c)=P(siblings+5);
        e[0].Init("tech_controller");
        if (i&2) Word(e[0].Address()+0x54)=3;
        e[0].Flag(0x9d)=!(i&4);
        group.Init("rg_unit_type");
        if (!(i&16)) tree.Add(group);
        U g=group.Address();
        Word(g+0x54)=5;
        Word(g+0x80)=U(i%3-1);
        Word(g+0x28)=P(choices);
        Word(g+0x2c)=Word(g+0x30)=P(choices+3);
        Word(g+0x7c)=Word(g+0x48)=P(defs[3]);
        for (int k=0;k<3;++k) {
            U p=choices[k]=tabs[k].Address();
            Word(p+0x54)=9;
            Word(p+0x50)=k;
            Word(p+0x40)=g;
            Byte(p+0x9d)=1;
            Word(p+0x7c)=Word(p+0x48)=P(defs[k]);
            defs[k][23]=k;
        }
        Word(0x18f458c)=tree.Address();
        Byte(0x18ca540)=(i&32)!=0;
        Word(0x18f252c)=i&64?g:0;
        Byte(0x18f4588)=(i&128)!=0;
        Word(0x18f4704)=0;
        Call(0xbf81d0,{U(bool(i&2))});
        Call(0xbf81f0,{U(bool(i&1))});
        Call(0xbf8210,{U(bool(i&4))});
        head[17]=0x101;
        head[0]=head[1]=P(cues[0]);head[2]=P(cues[1]);
        cues[0][0]=cues[0][1]=P(head);cues[0][2]=P(cues[1]);cues[0][17]=1;
        cues[1][0]=cues[1][2]=P(head);cues[1][1]=P(cues[0]);
        for (int k=0;k<2;++k) {
            stats32::Init(*reinterpret_cast<stats32::Text*>(cues[k]+3),k?"failure":"buy");
            stats32::Init(*reinterpret_cast<stats32::Text*>(cues[k]+10),k?"miss":"ok");
        }
        Word(0x18f4734)=P(head);
        Word(0x18f4738)=2;
    }
    ~Original() { Word(0x18f4734)=Word(0x18f4738)=0; }
    bool Faction(bool f,int key) {
        U event[16]{};
        event[6]=key;
        return frontend32::Dispatch(f?0xc02a90:0xc029f0,e[0],event,"factions");
    }
    bool Button(int kind,int button) {
        U event[16]{U(kind)};
        event[14]=U(button);
        return frontend32::Dispatch(0xc02440,e[0],event,"button");
    }
    bool Analog(int axis,int x,int y,int trigger) {
        U event[16]{12};
        event[10]=axis;
        event[11]=(U(x)&65535u)|(U(y)<<16);
        event[13]=trigger;
        return frontend32::Dispatch(0xc025e0,e[0],event,"analog navigation");
    }
    void State() {
        auto l=Call(0xbf81e0)&255,r=Call(0xbf8200)&255,d=Call(0xbf8220)&255;
        std::printf("(%d%d%d%d%d%d:%d) ",int(l),int(r),int(d),
                    Byte(0x18f4704),Byte(0x18f4705),Byte(0x18f4706),int(Word(group.Address()+0x80)));
    }
    void Mark(int bits) {
        if (bits&1) Call(0xbf8230);
        if (bits&2) Call(0xbf8240);
        if (bits&4) Call(0xbf8250);
    }
    void Tick() { Call(0xbfaac0); }
};
}
int main(int argc,char** argv) {
    using namespace researchnav;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    frontend32::Prepare();
    frontend32::focus=[](U p){Direction(p?int(Word(p+0x50)):-1);};
    HookJump(0xbfa7c0,reinterpret_cast<void*>(Closed));
    HookJump(0xc00e90,reinterpret_cast<void*>(Purchase));
    HookJump(0xb0ec80,reinterpret_cast<void*>(Cue));
    HookJump(0xbe0920,reinterpret_cast<void*>(Pause));
    HookJump(0xbfb400,reinterpret_cast<void*>(Refresh));
    HookJump(0xbfff80,reinterpret_cast<void*>(Tooltip));
    HookJump(0xc02010,reinterpret_cast<void*>(Previous));
    HookJump(0xc021e0,reinterpret_cast<void*>(Next));
    HookJump(0xb11c10,reinterpret_cast<void*>(Event));
    HookJump(0xb1f380,reinterpret_cast<void*>(Image));
    return Run<Original>(argc,argv);
}
