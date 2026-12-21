#include "blueprint_types.h"
#include "../physconst_fixture.h"

namespace physconst {
using namespace bvser32;
struct Original {
    static inline U type=0;
    static void Setup() {
        Redirect();
        for (U f:{0xb5e800,0x51c3f0,0x51c5f0,0x1079100,0x1079120,0xb661b0}) Call(f);
        type=bptest::Describe(0x15507ac,20);
        Check(Call(0x787c40)==type && Call(0x787e10)==type);
        U ops[26]{},ref[2]{},mem[5]{},other[2]{};
        for (U f:{0x789150,0x7891d0,0x7891e0}) Call(f,{P(ops)});
        for (U i:{18u,20u,21u,23u}) Check(ops[i]==Word(type+i*4));
        Call(0x7891f0,{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        floats::Print(*reinterpret_cast<U(*)[5]>(ref[0]));
        Call(0x789260,{},{ref[0]});
        Call(0x789270,{},{P(ref),P(mem)});
        Check(ref[0]==P(mem) && ref[1]==type);
        Check(Call(0x787bf0,{},{P(ref)})==P(mem) && Call(0x890300,{},{P(ref)})==P(mem));
        for (U f:{0x787c30,0x789340}) {
            Call(f,{P(mem),0,0,0,P(other)});
            Check(!std::memcmp(other,ref,sizeof ref));
        }
        floats::Print(mem);
        Call(0x7892e0,{},{P(mem)});
        std::puts("");
    }
    static void Save(FILE* f,const Data& d) {
        Writer a(f);
        U p=P(d.params);
        switch (d.i%5) {
        case 0: a.Write(type,const_cast<float*>(d.params)); break;
        case 1: Call(0x788ab0,{},{P(&a),p,0,0});break;
        case 2: Call(0x789330,{P(&a),p});break;
        case 3: Call(0x7893b0,{P(&a),p});break;
        default: Call(0x789400,{},{p,P(&a)});break;
        }
        if (d.i%7==0) p=0;
        if (d.i%3==0) Call(0x787900,{p,P(&a)},{0});
        Call(0x88f7e0,{0,p},{P(&a)});
        Call(0x787900,{p,P(&a)},{0});
    }
    static void Load(FILE* f,U i) {
        Reader a(f);
        float obj[5]{0,0,0,1,2};
        switch (i%5) {
        case 0: a.Read(type,obj); break;
        case 1: Call(0x788a60,{},{P(&a),P(obj),0,0});break;
        case 2: Call(0x7892f0,{0,0,0,0,P(&a)},{P(obj)});break;
        case 3: Call(0x789370,{0,0,0,0,P(&a)},{P(obj)});break;
        default: Call(0x7893c0,{0,0,0,0,P(&a)},{P(obj)});break;
        }
        floats::Print(obj);
        U first=0,p=0,last=0;
        if (i%3==0) Call(0x7878a0,{0,0,0,0,P(&a),P(&first)});
        Call(0x88f770,{0,0,0,0,0,P(&a)},{P(&p)});
        Call(0x7878a0,{0,0,0,0,P(&a),P(&last)});
        Check(bool(p)==bool(i%7) && last==p && (i%3 || first==p));
        if (p) {
            floats::Print(*reinterpret_cast<U(*)[5]>(p));
            Call(0x789260,{},{p});
        }
    }
    static void Done() {
        bptest::ReleaseType(type);
        U temp[26]{};
        Call(0xb5cb00,{0,P(temp)});
        temp[0]=Word(type);
        Call(0x788a10,{0,0,0,0,P(temp)});
        Check(temp[0]==0x131f4a4);
        for (U f:{0x10ad6e0,0x788ac0,0x788af0,0x789170,0x788b20,0x10ad680}) Call(f);
    }
};
} // namespace physconst

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return physconst::Cases<physconst::Original>(argc,argv);
}
