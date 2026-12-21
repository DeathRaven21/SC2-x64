#include "brain_personality.h"

namespace brainperson {
using namespace brainperson32;
struct Original {
    U sim=0x1381b24;
    static void Register() {
        brainperson32::Register();
        bptest::Describe(0x15438f0,8);
        bptest::Describe(0x153fb6c,0x17c);
        Require(Call(0x675d30)==pair && Call(0x675b50,{0,0x18d71e4})==pair);
        Require(Call(0x675bb0,{0,0x18d725c})==profile && Call(0x675c10,{0,0x18d72d4})==profile);
        for (U j:{0,1}) {
            U data[26]{};
            Call(0xb5cb00,{0,P(data)});
            if (j) Call(0x672a70,{P(data)});
            Call(j ? 0x672a30:0x672800,{0,0,0,0,P(data)});
            Require(data[0]==0x131f4a4);
        }
        U count=Call(0x675c60)+0x24;
        Require(!Word(count) && Call(0x675ae0,{},{9})==9 && Word(count)==1);
        Call(0x675b00);
        Require(!Word(count));
        U p=Create(0x675e10),ref[2]{};
        Call(0x675e20,{p,0,0,0,P(ref)});
        Require(ref[0]==p && ref[1]==profile && Call(0x63cee0,{},{P(ref)})==p);
        Delete(p);
    }
    static void Finish() {
        Require(!Word(Call(0x675c60)+0x24));
        brainperson32::Finish();
    }
    static void Pairs(U a,const Sample& d,bool read) {
        for (U j=0;j<9;++j) {
            U owner[2]{},v[2]{};
            if (!read) {
                v[0]=Raw(d.Value(60+j));
                v[1]=Raw(d.Value(80+j));
                if (j==0) Call(0x675d70,{0,0,0,0,a,P(v)});
                else if (j==1) Call(0x672880,{},{a,P(v),0,0});
                else if (j&1) Call(0x676e30,{},{a,P(v),P(owner)});
                else Require(Call(0x676dc0,{0,0,0,0,0,a},{P(v),P(owner)})==a);
            } else {
                if (j==0) Call(0x675d50,{P(v),0,0,0,a});
                else if (j==1) Call(0x672850,{},{a,P(v),0,0});
                else if (j&1) Call(0x676e00,{0,0,0,0,a},{P(v),P(owner)});
                else Require(Call(0x676d80,{a},{P(v),P(owner)})==a);
                Require(v[0]==Raw(d.Value(60+j)) && v[1]==Raw(d.Value(80+j)));
            }
        }
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        U p=d.Present()?Create():0,owner[2]{};
        if (p) Fill(p,P(&sim),d);
        Writer a(f);
        cmdlist32::Bind(a,false,P(&sim),Lookup(0x153feb4));
        Pairs(P(&a),d,false);
        switch (d.Mode()) {
        case 0: a.Write(profile,reinterpret_cast<void*>(p)); break;
        case 1: Call(0x672bb0,{},{P(&a),p,0,0}); break;
        case 2: case 3: Call(d.Mode()==2?0x675e60:0x675ed0,{p},{P(&a)}); break;
        case 4: Require(Call(0x63cb60,{P(owner),p},{P(&a)})==P(&a)); break;
        case 5: Require(Call(0x63bd40,{P(&p),P(owner)},{P(&a)})==P(&a)); break;
        default: Call(0x63c120,{P(&p),P(owner),0,0,0,P(&a)}); break;
        }
        Delete(p);
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        U p=d.Mode()==4 ? 0:Create(),owner[2]{};
        Reader a(f);
        cmdlist32::Bind(a,true,P(&sim),Lookup(0x153feb4));
        Pairs(P(&a),d,true);
        switch (d.Mode()) {
        case 0: a.Read(profile,reinterpret_cast<void*>(p)); break;
        case 1: Call(0x672ba0,{},{P(&a),p,0,0}); break;
        case 2: case 3: Call(d.Mode()==2?0x675e50:0x675ec0,{p},{P(&a)}); break;
        case 4: Require(Call(0x63caf0,{P(owner),0,0,0,0,P(&a)},{P(&p)})==P(&a)); break;
        case 5: Require(Call(0x63ba10,{P(&a),0,0,0,P(&p)},{P(owner)})==P(&a)); break;
        default: Call(0x63c0f0,{0,0,0,0,P(&p),P(&a)},{P(owner)}); break;
        }
        Require(bool(p)==d.Present());
        if (p) Verify(p,P(&sim),d);
        Delete(p);
    }
};
} // namespace brainperson
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<brainperson::Original>(argc>1 ? std::atoi(argv[1]):512,"brainperson32.tmp");
}