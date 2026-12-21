#include "unit_runtime.h"
#include "unit_weapon.h"
#include "height_map.h"
#include "../attackselection_fixture.h"

namespace attackselection {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Category {
    U data[10]{};
    void Set(U mask) { data[4]=P(data+8);data[5]=P(data+9);data[8]=mask; }
};
struct Rules {
    U methods[51]{},vt=P(methods);
    Category benign;
    static U __thiscall Lookup(void* self,const char* name) {
        Check(!std::strcmp(name,"BENIGN"));return P(self)+4;
    }
    Rules() { methods[50]=P(reinterpret_cast<void*>(Lookup)); }
};
struct Army {
    U methods[9]{},recon[20]{},reconVT=P(recon);
    U values[count+1]{},vt=P(methods),pad[0x160/4]{};
    static U __thiscall GetRecon(U* self) { return P(self-count-2); }
    static U __thiscall Find(U* self,U unit) { return self[Word(unit+0x198)+1]; }
    Army() {
        methods[8]=P(reinterpret_cast<void*>(GetRecon));
        recon[19]=P(reinterpret_cast<void*>(Find));
        U p=P(&vt);
        Word(p+0x128)=p+0x138;Word(p+0x12c)=p+0x13c;Word(p+0x138)=2;
    }
};
struct Original {
    Rules rules;
    Army army;
    terrain32::Map heights{16,16};
    U map[0x1578/4]{P(&heights),0,0,0,16,16},sim[0xb70/4]{},body[0x900/4]{},foes[3][3]{{0,0,0},{0,0,1},{0,0,2}};
    U bp[0x3c0/4]{},attacker[0xb0/4]{0x1367f84},a=P(attacker),motion[0xe0/4]{};
    U bodies[count][0x900/4]{},blips[count][0x780/4]{},records[count][13]{};
    unit32::Unit owner,targets[count];
    weaponunit32::Weapon guns[3];
    U slots[3]{guns[0].Obj(),guns[1].Obj(),guns[2].Obj()},w=slots[0],u=owner.Obj(),b=P(bp);
    U ptrs[2*(count+1)]{},list[4]{P(ptrs),P(ptrs)},entries[count]{},black[3]{};
    Category priorities[4]{};
    Original() {
        for (U f:{0x10671e0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x1098220,0x106fdf0}) Call(f);
        Word(0x18cebbc)=0x7fc00000;
        std::fill_n(heights.Data(),17*17,384);
        Word(P(sim)+0x8cc)=P(&rules.vt);Word(P(sim)+0x8d0)=P(map);
        Word(u+0x198)=10;Word(u+0x19c)=P(body);Word(u+0x1ac)=P(sim);
        Word(u+0x1b0)=P(&army.vt);Word(u+0x848)=a;
        Word(u+0xa0)=Word(u+0xd8)=Bits(1);Word(u+0xb0)=Word(u+0xb8)=Bits(8);Word(u+0xb4)=Bits(3);
        Word(a+0x40)=u;Word(a+0x44)=slots[1];
        Word(a+0x90)=P(slots);Word(a+0x94)=P(slots+3);
        Word(w+0x44)=P(sim);Word(w+0x48)=b;Word(w+0x50)=a;Word(w+0x54)=u;
        Word(w+0x7c)=127;Word(w+0x98)=~0u;Word(w+0xd0)=Bits(50);
        Word(w+0x164)=P(priorities);Word(w+0x174)=P(black);
        Call(0x5aa410,{0,0,0,0,b+0x288});Word(b+0x84)=6;
        for (U j=0;j<count;++j) {
            auto v=targets[j].Entity(),blip=P(blips[j]);
            Word(blip)=0x136715c;Word(blip+0x75c)=P(records[j]);
            Word(blip+0x2cc)=v+4;Word(v+0x190)=j;
            Word(P(bodies[j])+0x5c)=j;
            Word(P(bodies[j])+0xb4)=Bits(1);
        }
    }
    ~Original() { Call(0x5a7c20,{b+0x288}); }
    void CheckVector() {
        U refs[4]{},vec=P(refs),first=targets[0].Entity(),second=targets[1].Entity();
        Call(0x699320,{vec});
        Call(0x69a200,{0,0,0,0,12,vec});
        Call(0x699380,{0,0,vec,0,0,P(&first)});
        Call(0x69b160,{2},{vec,refs[2],P(&second)});
        Call(0x69b160,{1},{vec,refs[1]+4,P(&first)});
        Call(0x69b160,{3},{vec,refs[2]-4,P(&second)});
        Check(Call(0x699360,{0,vec})==7);
        for (U i=0;i<7;++i) Check(Word(Call(0x699370,{vec,0,i}))==(i<2?first:second));
        Call(0x69a240,{0,0,0,0,vec});
        Call(0x699330,{0,0,0,0,vec});
        Check(!refs[1] && !refs[2] && !refs[3]);
    }
    void Prepare(const Sample& s) {
        for (U j=0;j<count;++j) {
            auto& t=s.targets[j];
            U v=targets[j].Entity(),blip=P(blips[j]),e=entries[j]=t.blip?blip:v;
            army.values[j]=t.missing?0:blip;
            records[j][1]=t.flags;
            Word(e+0xa8)=Bits(t.x);Word(e+0xac)=Bits(t.y);Word(e+0xb0)=Bits(t.z);
            Word(e+0x98)=Word(e+0xd0)=Word(e+0x1ac)=Bits(1);
            for (U k=0;k<12;k+=4) Word(e+0x1bc+k)=Word(e+0xc4+k)=Word(e+0xa8+k);
            Word(e+0x14c)=t.layer;Word(e+0x1a4)=P(sim);Word(e+0x194)=P(bodies[j]);
            Word(e+0x1a8)=t.army>2?0:P(foes[t.army]);
            Word(e+0x1ec)=t.parent?u+12:0;Word(e+0x88)=t.excluded?2:0;
            Byte(e+0x184)=t.building;Byte(e+0x185)=t.dead;Byte(e+0x1a1)=t.destroyed;
            ptrs[2*j]=e+4;
        }
        list[1]=P(ptrs+2*s.length);
        rules.benign.Set(s.benign);
        Word(u+0x758)=s.motion?P(motion):0;Word(u+0x318)=s.attacking?8:0;
        Byte(P(body)+0x229)=s.unpack;Byte(P(body)+0x22a)=s.relocate;Byte(P(body)+0x22b)=s.check;
        Word(b+0xc8)=Bits(s.arc);Byte(b+0x123)=s.initiate;Byte(b+0x13c)=s.manualArc;
        Byte(b+0x136)=s.latch;Byte(b+0x138)=s.prefer;Byte(b+0x13a)=s.unique;Byte(b+0x140)=s.validate;
        Word(w+0xc8)=Bits(s.min*s.min);Word(w+0xcc)=Bits(s.max*s.max);
        Word(w+0xe4)=Bits(float(s.offset));Word(w+0x168)=P(priorities+s.levels);
        for (U i=0;i<s.levels;++i) priorities[i].Set(s.masks[i]);
        Word(w+0x178)=P(black)+(s.blocked<count?12:0);
        auto ptr=[&](U i){return i<count ? entries[i]+4:0;};
        black[0]=ptr(s.blocked);Word(w+0x60)=ptr(s.curr);
        Word(slots[1]+0x60)=ptr(s.secondary);Word(slots[2]+0x60)=ptr(s.third);
    }
    void Choose(const Sample& s,bool directional) {
        Word(a+0x50)=12;Byte(w+0x10f)=1;
        auto* result=reinterpret_cast<void*>(Call(0x694df0,{0,a},{w,P(list),Bits(s.radius),U(directional)}));
        U j=0;
        while (j<count && entries[j]!=P(result)) ++j;
        Check(j<count || !result);
        std::printf("%u,%u,%u ",j,Word(a+0x50),U(Byte(w+0x10f)));
    }
};
} // namespace attackselection
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return attackselection::Cases<attackselection::Original>(argc,argv);
}