#include "blueprint_types.h"
#include "../physbodyser_fixture.h"

namespace physconst {
using namespace bvser32;
struct Body {
    U constants;
    BodyFields fields;
    Body(U k,U i) : constants(k),fields(i) {}
};
static_assert(sizeof(Body)==0x60);

struct Original {
    static inline U type=0;
    static void Setup() {
        Redirect();
        for (U f:{0xb5e800,0x51c3f0,0x51c5f0,0x10670a0,0x10670c0,0x1079100,0x1079120,
                  0x787610,0x7869f0,0x787610,0x786a20,0x786af0,0x786b20,0x787670,0x786b50,
                  0x786ca0,0x786cd0,0x7876d0,0x786d00,0x1079010,0x1079030,0x1079060,0x10790a0,
                  0xb661b0}) Call(f);
        type=bptest::Describe(0x154e220,0x60);
        Check(Call(0x76b170)==type && Word(type+0x10)==0x7869a0 && Word(type+0x18)==0x786b80);
        Body tmp(0,0);
        U constants[5]{},ref[2]{};
        Call(0x785ad0,{P(&tmp),P(constants)});
        Check(tmp.constants==P(constants));
        floats::Print(tmp.fields);
        Call(0x7877f0,{P(&tmp),0,0,0,P(ref)});
        Check(ref[0]==P(&tmp) && ref[1]==type && Call(0x76ad60,{},{P(ref)})==ref[0]);
    }
    static void Save(FILE* f,const Data& d) {
        Writer a(f);
        U k=d.i%7?P(d.params):0;
        Body body(k,d.i);
        U p=P(&body),owner[2]{};
        switch (d.i%3) {
        case 0: a.Write(type,&body); break;
        case 1: Call(0x787830,{p,0,0,0,0,P(&a)});break;
        default: Call(0x787890,{p,0,0,0,0,P(&a)});break;
        }
        U result[2]{0,1};
        switch (d.i%5) {
        case 0: Call(0x786a50,{0,0,0,0,0,P(&a)},{p,P(result)});break;
        case 1: Call(0x786aa0,{0,0,0,0,0,P(&a)},{p,P(result)});break;
        case 2: Call(0x787750,{0,0,0,0,0,P(&a)},{p,P(result)});break;
        case 3: Check(Call(0x7877a0,{p,P(&a)},{P(owner)})==P(&a));break;
        default: Call(0x787850,{p,0,0,0,0,P(&a)},{P(owner)});break;
        }
        if (d.i%5<=2) Check(result[0]==1 && result[1]==1);
        if (d.i%11==0) p=0;
        switch (d.i%3) {
        case 0: Check(Call(0x76a6e0,{P(owner),p},{P(&a)})==P(&a));break;
        case 1: Check(Call(0x769bc0,{P(&p),P(owner)},{P(&a)})==P(&a));break;
        default: Call(0x76a0d0,{P(&p),P(owner),0,0,0,P(&a)});break;
        }
        Call(0x88f7e0,{0,k},{P(&a)});
    }
    static void Load(FILE* f,U i) {
        Reader a(f);
        Body tmp(0,i+1);
        for (U j=1;j<=3;++j) tmp.fields.data[j]=float(j+20);
        switch (i%3) {
        case 0: a.Read(type,&tmp);break;
        case 1: Call(0x787820,{P(&a),P(&tmp)});break;
        default: Call(0x787880,{P(&a),P(&tmp)});break;
        }
        tmp.fields.CheckLoaded(i,true);
        U first=0,k=0,p=0,owner[2]{};
        if (i%2) Check(Call(0x7877e0,{P(owner),P(&a),0,0,0,P(&first)})==P(&a));
        else Call(0x787840,{P(owner),0,0,0,P(&a),P(&first)});
        switch (i%3) {
        case 0: Check(Call(0x76a670,{P(owner),0,0,0,0,P(&a)},{P(&p)})==P(&a));break;
        case 1: Check(Call(0x769960,{P(&a),0,0,0,P(&p)},{P(owner)})==P(&a));break;
        default: Call(0x76a0a0,{0,0,0,0,P(&p),P(&a)},{P(owner)});break;
        }
        Call(0x88f770,{0,0,0,0,0,P(&a)},{P(&k)});
        Check(k==first && bool(k)==bool(i%7) && bool(p)==bool(i%11));
        if (p) {
            auto& b=*reinterpret_cast<Body*>(p);
            Check(b.constants==k);
            b.fields.CheckLoaded(i,false);
            Call(0x7877d0,{},{p});
        }
        if (k) {
            floats::Print(*reinterpret_cast<U(*)[5]>(k));
            Call(0x789260,{},{k});
        }
    }
    static void Done() {
        bptest::ReleaseType(type);
        U tmp[26]{};
        Call(0xb5cb00,{0,P(tmp)});
        tmp[0]=Word(type);
        Call(0x785a80,{0,0,0,0,P(tmp)});
        Check(tmp[0]==0x131f4a4);
        for (U f:{0x10ad650,0x10ad620,0x10ad5f0,0x10ad590,0x10ad6e0,0x10ad680}) Call(f);
    }
};
} // namespace physconst

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return physconst::Cases<physconst::Original>(argc,argv);
}
