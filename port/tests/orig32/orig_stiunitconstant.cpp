#include "sti_unit_constant.h"

namespace unitconstant {
using namespace unit32;

struct Constant {
    bool x;
    U tree,control;
    bool y;
    std::array<float,3> f;
    bool z;
};
static_assert(sizeof(Constant)==32 && offsetof(Constant,f)==16);

struct Original : Setup {
    AttributesSetup attrs{*this};
    U data{},stats{};
    stats32::Stats trees[3]{};
    Original() {
        stats32::PrepareValues();
        for (U f:{0x41bfa0,0x41d380,0x41c270,0x41d3e0,0x41c4e0,0x41d060,0x41e320,
                  0x6158a0,0x6158d0,0x615e10,0x615900,0x106bb20,0x106bb40,0xb661b0}) Call(f);
        U temp[25]{};
        Call(0x615870,{P(temp)});
        Check(temp[3]==1);
        stats=Lookup(0x151cee4);
        data=Lookup(0x153e664);
        Check(data==Call(0x617250) && Word(data+8)==32 && Word(data+12)==1);
        attrs.CheckType(data,0x615880,0x615890);
        for (U j=0;j<3;++j) {
            auto& t=trees[j];
            Call(0x40b650,{0,0,0,0,P(&t)});
            auto* item=stats32::Lookup(t,"Unit/Test");
            stats32::SetInt(*item,ExpectedValue(j+1));
            U ref[]{P(&t),stats};
            Check(Call(0x61b150,{},{P(ref)})==P(&t));
        }
    }
    ~Original() {
        for (auto& t:trees) Call(0x40b880,{0,0,0,0,P(&t)});
        Call(0x10a3ec0);
        Call(0x10a3e60);
    }
    void Save(FILE* f,U n) {
        bvser32::Writer a(f);
        Bind(a);
        attrs.Bind(a);
        Attributes v{};
        v.Init();
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            attrs.Fill(v,i);
            Attributes copy{};
            copy.Copy(v);
            attrs.Verify(copy,i);
            copy.Destroy();
            Input s(i);
            U j=StatsId(i);
            Constant c{s.flags[0],j ? P(&trees[j-1]):0,0,s.flags[1],s.constant,s.flags[2]};
            U w=P(&a);
            switch (i%5) {
            case 0: a.Write(attrs.attr,&v); a.Write(data,&c); break;
            case 1:
                Call(0x6156a0,{},{w,P(&v),0,0});
                Call(0x615890,{},{w,P(&c),1,0});
                break;
            case 2:
                Call(0x617bb0,{w},{P(&v)});
                Call(0x617f90,{w,0,0,0,P(&c)});
                break;
            case 3:
                Check(Call(0x619d80,{0,0,0,0,0,w},{P(&v),0})==w);
                Check(Call(0x68ab80,{0,0,0,0,0,w},{P(&c),0})==w);
                break;
            default:
                Call(0x61a780,{},{w,P(&v),0});
                Call(0x68b0b0,{},{w,P(&c),0});
            }
            if (i%3==0) {
                Check(Call(0x619940,{P(&v.unit),w},{0})==w);
                Check(Call(0x619a40,{P(&c.tree),0},{w})==w);
            } else if (i%3==1) {
                Check(Call(0x61abb0,{v.unit,w},{0})==w);
                Check(Call(0x61ad60,{P(&c.tree),0},{w})==w);
            } else {
                Call(0x61a420,{P(&v.unit),0,0,0,0,w},{0});
                Call(0x61a5b0,{P(&c.tree),0,0,0,0,w});
            }
            for (U k=0;k<3;++k) {
                U p=P(&v.command)+k*4;
                if (i&1) Check(Call(0x619970+64*k,{0,0,0,0,0,w},{p,0})==w);
                else Call(0x61a480+112*k,{},{w,p,0});
            }
        }
        v.Destroy();
    }
    void TestShared(Constant& c) {
        U* src=&c.tree;
        U expected=c.control ? Word(c.control+4):0;
        U pair[2]{};
        for (U fn:{0x61b020,0x61b490}) {
            pair[0]=pair[1]=123;
            Call(fn,{P(pair)});
            Check(!pair[0] && !pair[1]);
        }
        for (U fn:{0x61ab40,0x61afb0,0x61b400,0x61b410,0x61b480})
            Check(Call(fn,{P(src)})==c.tree);
        for (U fn:{0x61b030,0x61b050}) {
            U other[]{c.tree,c.control};
            Call(fn,{P(pair),P(other)});
            Check(!other[0] && !other[1]);
            Call(fn,{P(pair),P(pair)});
            Call(fn,{P(pair),P(other)});
            Check(other[0]==c.tree && other[1]==c.control);
        }
        for (U fn:{0x61b1d0,0x61b1e0}) {
            U p=c.tree;
            Call(fn,{P(pair),P(&p)});
            Check(!p && pair[0]==c.tree);
            Call(fn,{P(pair),P(&p)});
        }
        for (U fn:{0x61b420,0x61b440}) {
            Call(fn,{P(pair),P(src)},{0});
            Check(pair[0]==c.tree && pair[1]==c.control);
            if (c.control) Check(Word(c.control+4)==expected+1);
            Call(0x61b510,{P(pair)});
        }
        pair[1]=0;
        for (U k=0;k<2;++k) {
            Check(Call(0x61af20,{P(src),0,0,0,P(pair)})==P(pair));
            if (c.control) Check(Word(c.control+4)==expected+1);
        }
        Call(0x61af50,{P(pair)});
        Check(!pair[0] && !pair[1]);
        if (c.control) Check(Word(c.control+4)==expected);
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        Bind(a);
        attrs.Bind(a);
        Attributes v{};
        v.Init();
        Constant c{},extra{};
        U refs[4]{};
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            U r=P(&a);
            switch (i%5) {
            case 0: a.Read(attrs.attr,&v); a.Read(data,&c); break;
            case 1:
                Call(0x615690,{},{r,P(&v),0,0});
                Call(0x615880,{},{r,P(&c),1,0});
                break;
            case 2:
                Call(0x6178e0,{P(&v),r});
                Call(0x617f10,{P(&c),0,0,0,r});
                break;
            case 3:
                Check(Call(0x619b40,{r},{P(&v),0})==r);
                Check(Call(0x68aa80,{r},{P(&c),0})==r);
                break;
            default:
                Call(0x61a750,{0,0,0,0,r},{P(&v),0});
                Call(0x68b080,{0,0,0,0,r},{P(&c),0});
            }
            attrs.Verify(v,i);
            unitconstant::Verify(i,c.f,c.x,c.y,c.z);
            U j=StatsId(i);
            Check(bool(c.tree)==bool(j) && bool(c.control)==bool(j));
            if (j) {
                if (!refs[j]) refs[j]=c.control;
                Check(refs[j]==c.control);
                auto& tree=*reinterpret_cast<stats32::Stats*>(c.tree);
                auto* item=stats32::Lookup(tree,"Unit/Test",false);
                Check(item && item->mValue==ExpectedValue(j));
            }
            U bp=123;
            if (i&1) {
                Check(Call(0x619870,{0,r,0,0,0,P(&bp)})==r);
                Check(Call(0x619a30,{0,P(&extra.tree),0,0,r})==r);
            } else {
                Call(0x61a410,{0,0,0,0,r,P(&bp)});
                Call(0x61a5a0,{0,P(&extra.tree)},{r});
            }
            Check(bp==v.unit && c.tree==extra.tree && c.control==extra.control);
            TestShared(c);
            for (U k=0;k<3;++k) {
                int value=123;
                if (i&1) Check(Call(0x619880+64*k,{r},{P(&value),0})==r);
                else Call(0x61a450+112*k,{0,0,0,0,r},{P(&value),0});
                Check(U(value)==Word(P(&v.command)+k*4));
            }
        }
        Check(attrs.catalog.finds==int(n>=2));
        if (n>=2) Check(attrs.catalog.lookup=="test-unit");
        Call(0x68d0a0,{P(&extra)});
        Call(0x68d0a0,{P(&c)});
        v.Destroy();
    }
};
} // namespace unitconstant

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<unitconstant::Original>(argc>1 ? std::atoi(argv[1]) : 256,"stiunitconstant32.tmp");
}
