#include "fx_vectors.h"

namespace fxvectors {
struct Original {
    U floats,textures;
    Original() {
        Setup();
        Call(0xb661b0);
        floats=bptest::Describe(0x154c80c,0x10);
        textures=bptest::Describe(0x154c830,0x10);
        Check(floats==Call(0x73cf10) && floats==Call(0x73cf50));
        Check(textures==Call(0x73cf30) && textures==Call(0x73cf70));
        for (U type:{floats,textures}) {
            U temp[26]{};
            bptest::ReleaseType(type);
            Call(0xb5cb00,{0,P(temp)});
            temp[0]=Word(type);
            Call(type==floats?0x73c290:0x73c310,{0,0,0,0,P(temp)});
            Check(temp[0]==0x131f4a4);
        }
    }
    template<class A> void Transfer(A& a,Data d,bool read) {
        U src[30]{},tex[7]{},f=P(src),t=P(tex),owner[2]{};
        if (d.i%2) {
            Call(0x73b950,{f,f+16});
            Call(0x73b960,{t,t+16});
        } else {
            Call(0x73afe0,{f});
            Call(0x73b000,{t});
        }
        Check(Call(0x739700,{0,f})==26 && Call(0x739800,{0,t})==3);
        if (read && d.i%3) Assign(f,t,{d.i+19});
        if (!read) {
            Assign(f,t,d);
            if (d.i%3) Call(0x739620,{t,15});
        }
        for (U pass=0;pass<2;++pass) {
            auto p=pass?t:f,type=pass?textures:floats;
            switch (d.i%4) {
            case 0:
                if (read) Call(0xb66560,{type,0,0,0,P(&a)},{p,P(owner)});
                else Call(0xb66df0,{P(&a),0,0,0,type},{p,P(owner)});
                break;
            case 1: Call(Word(type+(read?28:20)),{},{P(&a),p,0,P(owner)}); break;
            case 2:
                if (read) Check(Call(pass?0x73cbd0:0x73cb90,{P(&a)},{p,P(owner)})==P(&a));
                else Check(Call(pass?0x73ccd0:0x73cc90,{0,0,0,0,0,P(&a)},{p,P(owner)})==P(&a));
                break;
            default:
                if (read) Call(pass?0x73ce30:0x73cdc0,{0,0,0,0,P(&a)},{p,P(owner)});
                else Call(pass?0x73ce60:0x73cdf0,{},{P(&a),p,P(owner)});
                break;
            }
            if (d.i<2) bptest::Lexical(type,p);
        }
        Check(Call(0x739610,{0,t})==d.Textures() && Call(0x739570,{0,f})==d.Floats());
        if (read) Verify(f,t,d);
        if (read && d.Floats()>3) {
            Call(0x739580,{48,0,f});
            Check(Call(0x739700,{0,f})==48);
            U p=src[0],copy[3]{};
            Check(Call(0x739a50,{0,p,p+12},{P(copy)})==P(copy)+12);
            for (U j=0;j<3;++j) Check(copy[j]==d.Saved(j));
            Call(0x7395a0,{0,0,p+12,0,p+4},{f});
            Check(Word(p+4)==d.Saved(3) && Call(0x739570,{0,f})==d.Floats()-2);
            Check(Call(0x739c30,{p+8,0,P(copy),0,0,p})==P(copy)+8);
            Check(copy[0]==d.Saved(0) && copy[1]==d.Saved(3));
        }
        if (d.Textures()>3) {
            U p=tex[0],last=Word(p+8);
            Call(0x739640,{0,p+8,0,0,0,t},{p});
            Check(Word(p)==last && Call(0x739610,{0,t})==d.Textures()-2);
        }
        if (d.Textures()) Call(0x739a20,{0,0,0,0,tex[0]});
        const U reset[]{0x7392f0,0x739690,0x739810};
        Call(reset[d.i%3],{0,0,0,0,t});
        Call(d.i%3 ? (d.i%2 ? 0x739220:0x739710):0x7395e0,{0,0,0,0,f});
        Check(src[0]==f+16 && src[0]==src[1] && src[2]==f+sizeof(src));
        Check(tex[0]==t+16 && tex[0]==tex[1] && tex[2]==t+sizeof(tex));
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Writer a(f); Transfer(a,{i},false); }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Reader a(f); Transfer(a,{i},true); }
    }
    ~Original() { Finish(); }
};
} // namespace fxvectors

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<fxvectors::Original>(argc>1?std::atoi(argv[1]):512,"fxvectors32.tmp");
}
