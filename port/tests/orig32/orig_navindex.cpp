#include "orig32.h"
#include "../navindex_fixture.h"
#include <vector>

namespace navindex {
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
static std::uint16_t& Short(U p) { return *reinterpret_cast<std::uint16_t*>(p); }
static void __cdecl Visit(U,U who) { Value(Word(who)); }
static void __thiscall Collide(U a,U b) { Pair(Word(a),Word(b)); }
struct Original {
    std::vector<U> storage=std::vector<U>(planes*0x28080/4);
    U planner[2]{planes,P(storage.data())},agents[count][0x100/4]{},stats[count][0x38/4]{};
    U Index(U i) { return planner[1]+i*0x28080; }
    Original() {
        for (U i=0;i<planes;++i) Call(0xb58b20,{0,Index(i)});
        for (U i=0;i<count;++i) {
            U a=P(agents[i]);
            Word(a)=i;Word(a+8)=P(stats[i]);Word(a+0xa0)=1;
            Call(0xb58af0,{a+0xb4});
            Word(a+0xd0)=a;
        }
    }
    void Apply(const Step& q) {
        U a=P(agents[q.agent]);
        Word(Word(a+8))=Bits(q.radius);Word(Word(a+8)+0x30)=Bits(q.padding);
        Word(a+0xcc)=q.mask;
        Short(a+0xf0)=42;Short(a+0xf2)=q.push?3:0;
        Word(a+0xe0)=Bits(100);Word(a+0xe4)=Bits(-100);
        if (q.op==0 || q.op==1) {
            Call(0xb35fb0,{a,0,0,0,0,0,Bits(q.x),Bits(q.z)});
            Call(0xb41a00,{q.plane,0,0,0,a},{P(planner)});
        } else if (q.op==2) Call(0xb41a90,{0,0,0,0,a});
        else if (q.op==3) Call(0xb41a00,{255,0,0,0,a},{P(planner)});
        else if (q.op==4) {
            if (U idx=Word(a+0xd4)) {
                Word(a+0xc)=Bits(q.x);Word(a+0x10)=Bits(q.z);
                for (int j=0;j<2;++j)
                    Value(Call(0xb58d00,{0,0,0,0,a+0xb4},{idx,Bits(q.x),Bits(q.z)})&255);
            }
        } else Call(0xb35ed0,{0,0,0,0,0,a,Bits(q.x)},{Bits(q.z),1});
    }
    void Show(U i) {
        auto a=P(agents[i]);
        Value(Word(a+0xbc));Value(Short(a+0xc0));Value(Short(a+0xc2));
        for (U j=0;j<4;++j) Value(Short(a+0xc4+2*j));
        Value(Short(a+0xf0));Value(Short(a+0xf2));Value(Word(a+0xe0));Value(Word(a+0xe4));
        for (U k=0;k<planes;++k) {
            auto idx=Index(k);
            Value(idx==Word(a+0xd4));
            Value(Word(idx));
            for (U j=0;j<10;++j) Value(Word(idx+0x54+j*4));
        }
    }
    void Query(const Step& q) {
        U skip=q.skip<count?P(agents[q.skip]):0;
        Call(0xb58ec0,{},{Index(q.plane),skip,Bits(q.x),Bits(q.z),Bits(q.reach),
                          P(reinterpret_cast<void*>(Visit)),q.mask});
    }
    void Area(const Step& q) {
        U found[count+1]{},out[2]{P(found+1),P(found+1)};
        U buffer[count+1]{};
        buffer[0]=P(buffer+count+1);found[0]=P(found+count+1);
        Word(0x18f2854)=Word(0x18f2858)=P(buffer+1);
        auto report=[&](U ok) {
            Value(ok&255);Value((out[1]-out[0])/4);
            for (U addr=out[0];addr<out[1];addr+=4) Value(Word(Word(addr)));
        };
        report(Call(0xb41fd0,{P(out)},{P(planner),Bits(q.x),Bits(q.z),Bits(q.reach)}));
        report(Call(0xb421a0,{P(out),0,0,0,0,0,0,0,0,Bits(q.reach),Bits(q.radius*.25f)},
                    {P(planner),Bits(q.x),Bits(q.z)}));
        Call(q.op&1?0xb41ca0:0xb41e60,{},
             {P(planner),Bits(q.x),Bits(q.z),Bits(q.reach),Bits(q.padding+.5f),q.mask});
        Word(0x18f2854)=Word(0x18f2858)=0;
        for (auto& a:agents) {
            Value(a[0x98/4]);Value(a[0x9c/4]);
        }
    }
    void Pairs() {
        for (U k=0;k<planes;++k) ++Short(Index(k)+0x2807c);
        for (auto& cell:agents) {
            U a=P(cell),index=Word(a+0xd4);
            if (!index) continue;
            auto* cfg=reinterpret_cast<float*>(Word(a+8));
            Call(0xb59140,{},{index,a+0xb4,Word(a+0xc),Word(a+0x10),Bits(cfg[12]+cfg[0])});
        }
    }
};
} // namespace navindex
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xb45990,reinterpret_cast<void*>(navindex::Collide));
    return navindex::Run<navindex::Original>(argc,argv);
}
