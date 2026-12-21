#include "weapon_script.h"
#include "unit_runtime.h"
#include "../weaponimpact_fixture.h"
#include <cstdarg>

namespace impacttest {
using bvser32::Word;
using floats::Bits;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static int __cdecl Format(char* dest,size_t count,const char* fmt,va_list args) {
    return _vsnprintf(dest,count,fmt,args);
}
struct Original {
    unit32::Unit owner;
    unit32::Entity desired,current;
    weaponunit32::Weapon weapon,spare;
    U u=owner.Obj(),d=desired.Obj(),c=current.Obj(),w=weapon.Obj();
    U bp[0x3c0/4]{},sim[0xb70/4]{},at[0xb0/4]{},a=P(at);
    U task[13]{},t=P(task),thread;
    U p[0x2d0/4]{},q[0x2d0/4]{},beam[0x2d0/4]{};
    Original() {
        HookJump(0xf21edc,reinterpret_cast<void*>(Format));
        Call(0x6936c0,{},{a});
        Word(u+0x848)=a;Word(a+0x40)=u;
        Word(u+0x198)=0x81000001;Word(u+0x1ac)=P(sim);
        Word(d+0x190)=0x82000002;Word(c+0x190)=0x83000003;
        Call(0xb7f3f0,{P(sim)+0x58});
        Check(!Call(0x7de730,{w}) && Call(0x6929d0,{w})==w+0x160);
        Word(w+0x44)=P(sim);Word(w+0x48)=P(bp);Word(w+0x50)=a;Word(w+0x54)=u;
        Call(0x7e5fc0,{w+0x170});
        Call(0x696820,{0,0,0,0,0,w},{t,a});
        thread=Call(0x408e30,{0,0,0,0,t,a+0x54},{0});
        Word(a+0x90)=P(&w);Word(a+0x94)=P(&w+1);
        Word(a+0xa0)=P(&t);Word(a+0xa4)=P(&t+1);
        U left=P(p)+0x2c8,right=P(q)+0x2c8,b=P(beam)+0x2c8;
        Call(0x694bc0,{0,a},{spare.Obj(),P(p)});Check(!Word(left));
        Call(0x694bc0,{0,a},{w,P(p)});
        Call(0x694bc0,{0,a},{w,P(q)});
        Call(0x694bc0,{0,a},{spare.Obj(),P(q)});
        Check(Word(right)==t+0x1c && Word(left)==t+0x1c);
        Call(0x697170,{0,0,P(p)});Check(!Word(left) && Word(right)==t+0x1c);
        Call(0x69a2c0,{left,t+0x18});Call(0x697170,{0,0,P(q)});
        Check(!Word(right) && Word(left)==t+0x1c);
        Call(0x694c40,{0,a},{w,P(beam)});Check(Word(b)==t+0x24);
        Call(0x6971a0,{0,0,P(beam)});Check(!Word(b));Call(0x69a3b0,{b,t+0x20});
        Check(Call(0x692aa0,{w})==u && Word(left)==t+0x1c && Word(b)==t+0x24);
        Check(Call(0x692a80,{w})==w+0x5c);
        Word(w+0x9c)=~0u;Call(0x6929f0,{w});Check(!Word(w+0x9c));
        Call(0x6929f0,{w});Call(0x6929e0,{w});Check(!Word(w+0x9c));
    }
    void Prepare(const Sample& s) {
        Call(0x408250,{t,1},{0});Call(0x7e1110,{w});
        Word(w+0x5c)=1;Call(0x664000,{w+0x60,s.Bit(0)?c:0});
        Word(a+0x68)=1;Call(0x664000,{a+0x6c,s.Bit(1)?d:0});
        Word(a+0x50)=6;Word(u+0x758)=s.Bit(2)?u:0;
        Word(u+0xcc)=Bits(s.Delta(10));Word(d+0xc4)=Bits(s.Delta(11));
        Word(c+0xc4)=Bits(s.Delta(12));
        Word(d+0x14c)=s.Bit(13)?16:1;Word(c+0x14c)=s.Bit(15)?16:1;
        Word(w+0x94)=s.index;Word(w+0x9c)=s.misses;Word(w+0xa0)=s.shots;
        Word(P(bp)+0xa0)=s.tries;Byte(P(bp)+0x130)=s.Bit(16);
        Byte(P(bp)+0x13b)=s.Bit(14);Byte(w+0x10f)=s.Bit(17);
        Word(w+0x80)=Bits(float(s.index));Word(w+0x84)=Bits(s.Delta(10));Word(w+0x88)=Bits(s.Delta(12));
        U xyz[3]{};Call(0x692a10,{P(xyz),w});Print(xyz);
        Print(Call(0x692a70,{w}));Print(Call(0x692a60,{0,w}));
        Print(Call(0x692a30,{w})&255);Print(Call(0x7de730,{w}));
    }
    void Event(U mode,U event) {
        if (!mode) Call(0x6973e0,{0,t+0x18},{event});
        else if (mode==1) Call(0x697440,{0,t+0x20},{event});
        else Call(0x6971d0,{},{t});
        Print(Call(0x692a00,{w}));Print(Word(a+0x50));Print(Word(w+0x5c));
        Print(Call(0x692a90,{w})&255);Print(U(Word(w+0x60)==c+4));
        Print(U(Byte(thread+24)));Print(Call(0x692a40,{w}));
        Print((Word(w+0x178)-Word(w+0x174))/12u);
        Print(Word(w+0x174)==Word(w+0x178)?0u:Word(Word(w+0x174)+8));
    }
    void Digest() {
        U words[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(words)});
        for (U word:words) Print(word);
        Call(0x664000,{w+0x60,0});Call(0x7e5fd0,{0,0,0,0,w+0x170});
        Call(0x6966e0,{0,t},{0});
        Check(!Word(P(p)+0x2c8) && !Word(P(beam)+0x2c8));
        Word(a+0x90)=Word(a+0x94)=Word(a+0xa0)=Word(a+0xa4)=0;
        Call(0x6937a0,{0,a},{0});
        Check(!Word(c+4) && !Word(d+4));
    }
};
} // namespace impacttest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=impacttest::Cases<impacttest::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}