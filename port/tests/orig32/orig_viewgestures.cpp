#include "entity_catch.h"
#include "../viewgestures_fixture.h"

namespace viewgestures {
using bvser32::Word;
static unsigned char& Byte(U a) { return *reinterpret_cast<unsigned char*>(a); }
static S& Axis(U a) { return *reinterpret_cast<S*>(a); }
static void __cdecl Command(const char* s) { std::printf(" [%s]",s); }
static U __cdecl Key(U key) { Check(key==306);return 0; }
static U expectedScene;
static void __cdecl Show(void* scene) {
    Check(P(scene)==expectedScene);
    std::printf(" +");
}
static void __cdecl Hide(void* scene) {
    Check(P(scene)==expectedScene);
    std::printf(" -");
}
static U __thiscall Destroy(void* self,U flags) {
    Check(flags==1);
    std::printf(" X");
    return Call(0x98d370,{0,P(self)},{0});
}

struct Probe {
    U object[0x920/4]{},view=P(object),session[0x530/4]{},user=P(session);
    U data[0x60/4]{},form=P(data),panel[0x40/4]{},scene=P(panel);
    U slots[6]{P(reinterpret_cast<void*>(Destroy)),0,0,0,0x98d360,0};
    U drag[15]{P(slots)},other[2]{};
    Probe() {
        expectedScene=scene;
        Word(0x18ca63c)=user;
        Word(view+0x7d0)=user;
        Word(user+0x41c)=form;
        Call(0xa367c0,{},{form});
        Call(0x9c5d40,{0,0,0,0,user+0x4e4});
        Byte(0x18ca540)=0;
    }
    ~Probe() {
        Call(0x9c2560,{user+0x4e4});
        Call(0x9ca220,{form});
    }
    void Begin(Plan p) {
        Word(0x18f3b28)=p.Bit(0)?view:0;
        Byte(0x18f489c)=p.Bit(1);
        Word(0x18f48a4)=p.Bit(2)?scene:0;
        Byte(scene+0x25)=p.Bit(3);
        Byte(scene+0x24)=p.Bit(4);
        Byte(0x18f4974)=p.Bit(5);
        Word(0x18ca66c)=p.Bit(6)?P(reinterpret_cast<void*>(viewgestures::Hide)):0;
        Word(0x18ca770)=p.Bit(7)?P(reinterpret_cast<void*>(Show)):0;
        Byte(view+0x7b8)=p.Bit(2);Byte(view+0x7b9)=p.Bit(3);
        U j=0;
        for (U offset:{0x862,0x864,0x874,0x876,0x868,0x878}) Axis(view+offset)=p.Axis(j++);
        Byte(form+12)=1;Word(form+16)=1;
        Byte(user+0x4f4)=1;Word(0x18f4998)=1;Word(0x18f499c)=2;
        drag[0]=P(slots);
        if (p.Bit(4)) {
            Call(0xc2b170,{view+0x8ac,P(drag)});
            if (p.Bit(6)) Call(0xc2b170,{P(other),P(drag)});
        }
    }
    void Pause(bool v) { Call(0xc28210,{},{U(v)}); }
    void Cancel() { Call(0xc28720,{view}); }
    void Start() { Call(0xc283f0,{view}); }
    void Hide() { Call(0xc28290,{0,view}); }
    void Toggle(bool v) { Call(0xc06f30,{0,U(v)}); }
    void Active(bool v) { Call(0xb213c0,{scene,U(v)}); }
    void Trace() {
        Dump(Axis(view+0x862),Axis(view+0x864),Axis(view+0x874),Axis(view+0x876),Axis(view+0x868),
             Axis(view+0x878),Byte(view+0x7b8),Byte(view+0x7b9),Word(view+0x8ac),Byte(form+12),
             Word(form+16),Byte(0x18f4974),Byte(scene+0x24),Byte(scene+0x25),Byte(user+0x4f4),
             Word(0x18f4998),Word(0x18f499c));
    }
    void End() {
        Check(!drag[1] && !other[0] && !other[1] && !Word(view+0x8ac) && !Word(view+0x8b0));
        Check(!Word(user+0x4ec));
    }
};
static void CheckUnlink() {
    U object[0x920/4]{},node=P(object)+0x8ac,frame[]{0,P(object)};
    U drag[2]{},other[2]{},after[2]{};
    for (U entry:{0xc2b150,0x103c417,0x10550b0}) for (U j=0;j<8;++j) {
        if (j&1) Call(0xc2b170,{P(other),P(drag)});
        if (j&2) Call(0xc2b170,{node,P(drag)});
        if (j&4) Call(0xc2b170,{P(after),P(drag)});
        if (entry==0xc2b150) Call(entry,{0,node});
        else entitycatch32::InvokeCatch(entry,P(frame));
        Check(drag[1]==((j&4)?P(after):(j&1)?P(other):0));
        if (j&4) Check(after[1]==((j&1)?P(other):0));
        Word(node)=Word(node+4)=0;
        Call(0xc2b170,{P(other),0});
        Call(0xc2b170,{P(after),0});
        Check(!drag[1]);
    }
}
} // namespace viewgestures

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0x421000,reinterpret_cast<void*>(viewgestures::Command));
    HookJump(0x9a5820,reinterpret_cast<void*>(viewgestures::Key));
    viewgestures::CheckUnlink();
    viewgestures::Probe probe;
    viewgestures::Run(probe,argc>1?std::atoi(argv[1]):4096);
}
