#include "weapon_script.h"
#include "unit_runtime.h"
#include "height_map.h"
#include "../weaponassign_fixture.h"
#include <cstdarg>

namespace weaponassign {
using bvser32::Word;
using floats::Bits;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static int __cdecl PrintLog(FILE* file,const char* fmt,va_list args) {
    return std::vfprintf(file,fmt,args);
}
static int __cdecl Format(char* dest,size_t count,const char* fmt,va_list args) {
    return _vsnprintf(dest,count,fmt,args);
}
static U __thiscall GetRecon(U* self) { return self[1]; }
static U __thiscall FindBlip(U* self,U unit) { Check(self[2]==unit);return self[1]; }
struct Original : weaponvm::Script {
    terrain32::Map heights{8,8};
    U map[0x1578/4]{P(&heights)},sim[0xb70/4]{};
    unit32::Unit owner,victim;
    unit32::Entity plain;
    U u=owner.Obj(),body[0x900/4]{},bp[0x3c0/4]{};
    U blip[0x400/4]{0x136715c},b=P(blip);
    U armyMethods[9]{},reconMethods[20]{};
    U recon[3]{P(reconMethods),0,victim.Obj()},army[2]{P(armyMethods),P(recon)};
    weaponunit32::Weapon competitor;
    U attack[0xb0/4]{0x1367f84},slots[2]{competitor.Obj(),w};
    U targets[5]{0,plain.Obj(),victim.Entity(),b,victim.Entity()};
    scripttask32::Stage stage;
    U task[10]{},t=P(task),thread=0;
    explicit Original(FILE* f) : Script(setup) {
        HookJump(0xf04455,reinterpret_cast<void*>(PrintLog));
        HookJump(0xf21edc,reinterpret_cast<void*>(Format));
        Word(P(sim)+0x8d0)=P(map);Word(P(sim)+0x24)=P(f);
        Call(0xb7f3f0,{P(sim)+0x58});
        Word(u+0x198)=0x80000003;Word(u+0x19c)=P(body);Word(u+0x1ac)=P(sim);
        Word(u+0x848)=P(attack);Word(u+0x1b0)=P(army);
        armyMethods[8]=P(reinterpret_cast<void*>(GetRecon));
        reconMethods[19]=P(reinterpret_cast<void*>(FindBlip));
        Word(P(attack)+0x40)=u;
        Word(P(attack)+0x90)=P(slots);Word(P(attack)+0x94)=P(slots+2);
        U id=0x8000001e;
        for (U e:targets) if (e) {
            Word(e+0x190)=++id;Word(e+0x194)=P(body);
            Word(e+0x1a4)=P(sim);Word(e+0x14c)=1;
        }
        Word(P(bp)+0x84)=6;Word(P(bp)+0xc8)=Bits(180);
        Call(0x5aa410,{0,0,0,0,P(bp)+0x1dc+0xac});
        for (U item:slots) {
            Word(item+0x44)=P(sim);Word(item+0x48)=P(bp);Word(item+0x50)=P(attack);
            Word(item+0x54)=u;Word(item+0x7c)=127;Word(item+0x98)=U(-1);
        }
        Call(0x7e5fc0,{w+0x170});
        Word(w+0x58)=t;
        Check(Call(0x7dcc90,{0,0,0,0,0,w},{t})==t);
        thread=Call(0x408e30,{0,0,0,0,t,P(stage.data)},{0});
    }
    ~Original() {
        stage.Destroy();
        Call(0x7dcc40,{},{t});
        Call(0x7e5fd0,{0,0,0,0,w+0x170});
        Call(0x664000,{w+0x60,0});
        Call(0x664000,{u+0x794,0});
        Call(0x5a7c20,{P(bp)+0x1dc+0xac});
        for (auto e:targets) if (e) Check(!Word(e+4));
    }
    void Trace() {
        Print(Word(w+0x5c));Print(Word(w+0x74));
        auto e=Word(w+0x60);
        Print(e?Word(e-4+0x190):0u);
        Print(Word(w+0x68));Print(U(Byte(w+0x78)));
        Print(U(Byte(u+0x9b2))+2*U(Word(u+0x794)==b+4)+
              4*U(Byte(thread+0x18))+8*U(Byte(w+0x10f)));
        Print(Word(thread+0x14));Print(Word(w+0x9c));Print(Word(w+0xa0));
        Print(Word(w+0x174)==Word(w+0x178)?0u:Word(Word(w+0x174)+8));
    }
    void Run(const Sample& s) {
        Word(P(attack)+0x44)=s.primary?slots[s.primary-1]:0;
        Byte(w+0x10c)=s.active;Byte(slots[0]+0x10c)=s.competes;
        Byte(u+0x18c)=s.building;
        Word(u+0xcc)=s.moving?Bits(1):0;
        Byte(u+0x9b2)=0;Byte(w+0x10f)=1;
        Byte(P(bp)+0x140)=s.moving;Byte(P(bp)+0x130)=s.manual;
        Byte(P(bp)+0x121)=s.water==1;Byte(P(bp)+0x127)=s.water==2;
        recon[1]=s.known?b:0;
        Call(0x408250,{t,0},{0});Word(thread+0x14)=3;
        if (s.asleep) Call(0x4087f0,{thread});
        Call(0x7e1110,{w});
        Call(0x7e0f10,{0,0,0,0,plain.Obj(),w});
        Word(w+0x9c)=97;Word(w+0xa0)=31;
        U target[8]{s.type,0,0,Bits(s.x),Bits(1),Bits(2),16,1};
        Call(0x664000,{P(target+1),targets[s.which]});
        Print(Call(0x692650,{0,0,w+0x5c,0,P(target)})&255);
        auto selected=Call(0x693bc0,{0,P(attack)},{P(target)});
        Print(selected==slots[0]?1u:selected==w?2u:0u);
        Call(0x7df390,{P(target),0,0,0,0,w});
        Trace();
        Word(w+0x9c)=61;Word(w+0xa0)=11;
        target[6]=17;target[7]=0;
        if (s.type!=2) target[3]=Bits(s.x+1);
        Print(Call(0x692650,{0,0,w+0x5c,0,P(target)})&255);
        Call(0x7df390,{P(target),0,0,0,0,w});
        Trace();
        Call(0x7df240,{w});
        Call(0x664000,{P(target+1),0});
    }
    void Digest() {
        U words[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(words)});
        for (U word:words) Print(word);
    }
};
} // namespace weaponassign
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=weaponassign::Cases<weaponassign::Original>(argc,argv,"weaponassign32.tmp");
    weaponvm::Finish();
    return rc;
}
