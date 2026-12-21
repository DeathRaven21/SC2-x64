#include "entity_spawn.h"
#include "../shieldpanels_fixture.h"

namespace shieldpanels {
using namespace spawn32;
struct Original {
    U methods[18]{},rules[4]{P(methods)},random[625]{},raw[0x370/4]{},sim[0xb40/4]{};
    U e=P(raw),v=e+0x320,t=P(sim),head=t+0xae8;
    static U __thiscall Lookup(U* self,U name) {
        auto k=std::strcmp(Text(name),"first")?2u:1u;
        Show(k);
        return self[3]&(1u<<k) ? 0:P(self+k);
    }
    explicit Original(const Sample& s) {
        unit32::SetupEntity(e);
        methods[17]=P(reinterpret_cast<void*>(Lookup));rules[3]=(s.seed>>6)&6;
        Word(e+0x1a4)=t;Word(t+0x8cc)=P(rules);
        Word(t+0x920)=s.tick;Word(t+0x924)=P(random);
        Word(head)=Word(head+4)=head;
        Call(0x411580,{s.seed,0,P(random)});random[624]=s.start;
        Word(e+0x84)=Bits(s.scale);Word(e+0x36c)=1;
        Call(0x8ab430,{v});
    }
    ~Original() {
        Call(0x8ab450,{0,0,0,0,v});
        if (Word(e+0xfc)) Call(0xbbc8a0,{},{Word(e+0xfc)});
    }
    U Mesh(U p) { return p==P(rules+1)?1:p==P(rules+2)?2:p?3:0; }
    void Vector() {
        U a[3][8]{};
        for (U i=0;i<3;++i) { a[i][5]=7+i;a[i][7]=1; }
        Call(0x8ab490,{v,0,P(a[0])});
        Call(0x8ab490,{v,0,P(a[1])});
        Call(0x8abad0,{P(a[2]),v},{16});
        Call(0x8abad0,{P(a[1]),v},{5});
        Call(0x8ab9b0,{v},{Word(v)+32,P(a),P(a+2)});
        Call(0x8ab9b0,{v},{Word(v+4)-32,P(a),P(a+3)});
        U n=Call(0x8ab480,{0,v});Show(n);
        for (U i=0;i<n;++i) Show(Word(Call(0x8ab4e0,{i,v})+20));
        Call(0x8abdd0,{32,v});Show(Call(0x8abd90,{0,v}));
        Call(0x8abdf0,{0,Word(v)+4*32,0,0,0,Word(v)+32},{v});
        U remaining=Call(0x8ab480,{0,v});Show(remaining);
        for (U i=0;i<remaining;++i) Show(Word(Call(0x8abe30,{i,v})+20));
        Call(0x8abba0,{0,0,0,0,v});
        Call(0x8abb90,{v,v+16});
        Call(0x8abdd0,{5,v});Call(0x8abda0,{0,0,0,0,v});
        Check(Word(v)==v+16 && Word(v+4)==Word(v) && Word(v+8)==Word(v)+32);
    }
    void Create() {
        U a[7]{},b[7]{};SetText(P(a),"first");SetText(P(b),"second");
        Call(0x8a8bb0,{},{e,P(a),P(b)});
        Call(0x4034a0,{0,P(a)});Call(0x4034a0,{0,P(b)});
    }
    void Impact(const float* point,U tick) {
        Word(t+0x920)=tick;
        Call(0x8a8ea0,{P(point),0,0,0,e});
    }
    void Tick(U tick) {
        Word(t+0x920)=tick;
        Check(Call(0x8a8850,{0,e})==1);
    }
    void Clear() { Call(0x8a90c0,{0,0,0,0,e}); }
    void Trace(bool all) {
        Show((Word(v+8)-Word(v))/32);Show(random[624]);Show((Word(e+0x36c)>>8)&255);
        Show(Word(head)!=head);
        Word(head)=Word(head+4)=head;Word(e+0x60)=Word(e+0x64)=e+0x60;
        for (U p=Word(v);p<Word(v+4);p+=32) {
            if (all) {
                for (U i=0;i<4;++i) Show(Word(p+4*i));
                Show(Mesh(Word(p+16)));
            }
            Show(Word(p+20));Show(Word(p+24));Show(Word(p+28)&255);
        }
        Show((Word(e+0x100)-Word(e+0xfc))/52);
        if (all) for (U p=Word(e+0xfc);p<Word(e+0x100);p+=52) {
            Show(Mesh(Word(p)));
            for (U i=4;i<48;i+=4) Show(Word(p+i));
            Show(Word(p+48)&65535);
        }
    }
};
} // namespace shieldpanels
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return shieldpanels::Cases<shieldpanels::Original>(argc,argv);
}
