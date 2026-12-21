#include "unit_runtime.h"
#include "../reconvisibility_fixture.h"

namespace recon {
using bvser32::Word;
struct Rules {
    U table[0xcc/4]{},vt=P(table);
    struct Category { U helper=0,pad=0,first=0,unused=0;U begin=P(small),end=begin+4,cap=begin+8,original=begin,small[2]{}; };
    static_assert(sizeof(Category)==40);
    Category values[3]{};
    static U __thiscall Lookup(U self,const char* name) {
        auto* rules=reinterpret_cast<Rules*>(self-0xcc);
        std::printf("{%s}",name);
        for (U i=0;i<3;++i) if (!std::strcmp(categories[i],name)) return P(rules->values+i);
        std::abort();
    }
    Rules() {
        table[0xc8/4]=P(reinterpret_cast<void*>(Lookup));
        for (U i=0;i<3;++i) values[i].small[0]=exclusions[i];
    }
};
struct Original {
    Rules rules;
    U dims[3]{0,width+1,height+1},map[0x1550/4]{P(dims),0,2,1,width-1,height-2};
    U simData[0x960/4]{},sim=P(simData),armies[3][0x300/4]{},db[3][0x100/4]{};
    U list[3]{P(armies[0]),P(armies[1]),P(armies[2])},links[3]{};
    U intel[12]{},bp[0x900/4]{};
    unit32::Unit unit;
    unit32::Entity ordinary,blip;
    explicit Original(U mode) {
        U blank[0x100/4]{};
        Check(Call(0x67cea0,{},{P(blank)})==P(blank) && !blank[12] && !blank[16]);
        Call(0x67f330,{0,P(blank)},{0});
        Word(sim+0x938)=P(list);Word(sim+0x93c)=P(list+3);
        Word(sim+0x8d0)=P(map);Word(sim+0x8cc)=P(&rules.vt);
        for (U i=0;i<3;++i) {
            auto a=list[i],r=P(db[i]);
            Word(a)=0x137c9bc;Word(a+8)=i;
            Word(a+0x268)=sim;Word(a+0x270)=r;
            Word(a+0x108)=P(&links[i]);Word(a+0x10c)=P(&links[i])+4;
            Check(Call(0x67cb40,{},{r,a,(mode>>i)&1})==r);
            Check(Word(r+0x30)==a && Word(r+0x34)==P(map) && Word(r+0x38)==sim);
            for (U j=0;j<8;++j) {
                U g=Word(r+0x40+8*j);
                Check(bool(g)==bool(j>=2 || ((mode>>i)&1)));
                if (g) Show(Word(g+32));
            }
        }
        std::putchar('\n');
        Word(blip.Obj())=0x136715c;
        Word(unit.Entity()+0x194)=P(bp);
        Word(unit.Obj()+0x23c)=P(intel);
    }
    ~Original() { for (auto& d:db) Call(0x67f330,{0,P(d)},{0}); }
    void Step(const Input& v) {
        for (U i=0;i<3;++i) {
            links[i]=0;
            for (U k=0;k<3;++k) if (v.Allied(i,k)) links[i]|=1u<<k;
            for (U j=0;j<8;++j)
                if (U g=Word(P(db[i])+0x40+8*j)) {
                    auto data=reinterpret_cast<signed char*>(Word(g+4));
                    for (U k=0;k<Word(g+8)*Word(g+12);++k) data[k]=v.Value(i,j,k);
                }
        }
        map[0x1534/4]=v.water;map[0x1538/4]=Bits(2.5f);
        Word(list[0]+0x194)=v.full;
        Word(P(bp)+0x5c)=v.ordinal;
        for (U i=0;i<6;++i) reinterpret_cast<unsigned char*>(intel)[0x28+i]=v.Sensor(i);
        U r=P(db[0]);
        Show(Call(0x67e7a0,{0,r},{P(&v.point),v.mask}));
        Show(Call(0x67e7f0,{0,r},{P(&v.box),Bits(v.point.y),v.mask}));
        for (U e:{0u,unit.Entity(),ordinary.Obj(),blip.Obj()}) {
            if (e) {
                Word(e+0x14c)=v.layers;Word(e+0x1a8)=v.army==3?0:list[v.army];
                std::memcpy(reinterpret_cast<void*>(e+0xa8),&v.object,12);
                Show(Call(0x761460,{e,list[0]})&255);
            }
            Show(Call(0x67e840,{0,0,0,0,e,r},{P(&v.point),v.mask}));
            Show(Call(0x67e8f0,{0,0,0,0,e,r},{P(&v.box),Bits(v.point.y),v.mask}));
        }
    }
};
} // namespace recon
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return recon::Cases<recon::Original>(argc,argv);
}