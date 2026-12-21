#include "army_research.h"
#include "army_variable.h"
#include "../armyframe_fixture.h"

namespace armyframe {
using bvser32::Word;
using armyresearch32::Walk;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    U raw[0x320/4]{},econ[0x80/4]{},user[0x2c0/4]{},view[0x500/4]{};
    U a=P(raw),b=P(user),sides[2]{b,0},header[3]{},sync[3]{};
    armyresearch32::Data data{a};
    army32::Constants copy;
    army32::Variable& v=*reinterpret_cast<army32::Variable*>(a+0x88);
    army32::Variable out{};
    Original() {
        Call(0x81de10,{},{a+8});
        Word(a+0x274)=P(econ);
        out.Init();
        auto init=[](U p,U ctor,U flag) {
            U h=Word(p+4)=Call(ctor);
            Byte(h+flag)=1;Word(h)=Word(h+4)=Word(h+8)=h;
        };
        init(P(header),0x885270,0x31);
        init(b+0x2a0,0xaa5720,0x49);
        armyresearch32::InitMap(P(sync),false);
        Word(0x18ca63c)=P(view);
        view[0x408/4]=P(sides);
    }
    ~Original() {
        Word(0x18ca63c)=0;
        Call(0xaa2470,{b+0x2a0});
        Release(P(header));
        armyresearch32::ReleaseMap(P(sync),false);
        out.Destroy();v.Destroy();
        Call(0x81d960,{},{a+8});
    }
    static void Release(U map) {
        U h=Word(map+4),next=0;
        Check(Call(0x872580,{0,0,0,0,map,P(&next)},{Word(h),h})==P(&next));
        Check(!Word(map+8) && next==h && Word(h)==h && Word(h+4)==h && Word(h+8)==h);
        Call(0xbbc8a0,{},{h});
    }
    void CopyDefinitions(const Trial& q) {
        U h=Call(0x885270),map[]{0,h,0},n=0,it=h;
        Byte(h+0x31)=1;Word(h)=Word(h+4)=Word(h+8)=h;
        Call(0x8851e0,{P(map)},{P(header)});
        Check(map[2]==header[2]);
        if (map[2]) {
            Check(Call(0x81cd90,{Word(h+4)})==Word(h+8));
            Check(Call(0x8724e0,{Word(h+4)})==Word(h));
        }
        for (U j=0;j<map[2];++j) {
            Call(0x8163d0,{0,0,P(&it)});
            Check(it!=h);Show(Word(it+12));
        }
        if (map[2]) {
            for (U j=0;j<q.i%map[2];++j) Call(0x872500,{0,0,P(&it)});
            U next=0;
            Check(Call(0x8721f0,{},{P(map),P(&next),it})==P(&next));
            Show(next==h?~0u:Word(next+12));
        }
        if (map[2]>1) {
            U first=Word(h),end=Word(h+8),next=0;
            Check(Call(0x872580,{0,0,0,0,P(map),P(&next)},{first,end})==P(&next));
            Check(next==end);
        }
        Walk(P(map),[&](U id,U p) {
            ++n;Show(id);Text(reinterpret_cast<stats32::Text*>(p)->c_str());Show(Word(p+28));
        });
        Check(n==map[2]);Show(n);
        Release(P(map));
    }
    void Initialize(const Trial& q) {
        Word(a+8)=q.i;
        Call(0x405770,{0,a+12},{P(q.name.c_str()),U(q.name.size())});
        Call(0x405770,{0,a+0x28},{P("viewer"),6});
        Byte(a+0x44)=q.Flag(2);
        for (U j=0;j<q.Technologies();++j) {
            U pair[13]{q.Key(j)},def=P(pair+1),result[2]{};
            Call(0x80adb0,{0,0,0,0,def});
            auto name=q.Name(j);
            Call(0x405770,{0,def+20},{P(name.c_str()),U(name.size())});
            Word(def)=q.Value(j+2);Word(def+4)=q.Value(j);
            Call(0x812400,{data.definitions},{P(result),P(pair)});
            Call(0x8154c0,{},{def});
        }
    }
    void Start(const Trial& q) {
        Call(0x80e830,{0,a},{P(&copy),P(header)});
        Show(copy.index);Text(copy.name.c_str());Text(copy.label.c_str());Show(copy.flag);
        Show(header[2]);
        Walk(P(header),[](U id,U p) {
            Show(id);Text(reinterpret_cast<stats32::Text*>(p)->c_str());Show(Word(p+28));
        });
        CopyDefinitions(q);
        Call(0xaa3500,{},{b,P(header)});
        Word(b+0x2ac)=q.Value(50);
        Walk(b+0x2a0,[&](U id,U p) {
            U j=0;
            while (j<q.Technologies() && q.Key(j)!=id) ++j;
            Check(j<q.Technologies());
            U n=Word(p+0x20)=q.Budget(j);
            if (!n) return;
            U first=Word(p+0x2c)=Call(0xefe00e,{},{4*n});
            Word(p+0x30)=Word(p+0x34)=first+4*n;
            for (U k=0;k<n;++k) Word(first+4*k)=q.Value(11*j+k);
        });
        Call(0xaa3500,{},{b,P(header)});
    }
    void Tick(const Trial& q,U step) {
        Trial spec(q.i+step);
        spec.Economy(econ+8);
        Byte(P(econ)+0x78)=spec.Flag(3);
        v.words[0x108/4]=spec.Value(13);
        v.SetName(spec.name);
        v.words[0x164/4]=spec.Signals()?Trial::signal:Bits(spec.Number(30));
        v.words[0x188/4]=Bits(spec.Number(31));
        v.Add(0x118,spec.Value(22)%392);
        v.Add(0x78,spec.Value(23)%235);
        for (U j=0;j<=q.Technologies();++j) {
            U values[]{q.Key(j),spec.Value(j),q.Level(j,step)},result[2]{};
            Call(0x8115a0,{data.changes},{P(result),P(values)});
        }
        if (!step) Start(q);
        Call(0x80ebe0,{0,a},{P(&out)});
        Economy(v.words);Show(v.Flag(0x54));Economy(out.words);Show(out.Flag(0x54));
        Show(out.words[0x108/4]);
        Text(reinterpret_cast<stats32::Text*>(P(&out)+0xec)->c_str());
        Show(out.words[0x164/4]);Show(out.words[0x188/4]);
        for (U off:{0x118,0x78}) {
            U p=P(&out)+off;
            Show(Word(p));Show((Word(p+12)-Word(p+8))/4);
            for (U ptr=Word(p+8);ptr!=Word(p+12);ptr+=4) Show(Word(ptr));
        }
        Call(0x80ffe0,{0,a},{P(sync)});
        Show(Word(data.changes+8));Show(sync[2]);
        view[0x4c0/4]=q.Focus(step);
        Word(b+0x2b0)=q.Flag(step)?P(reinterpret_cast<void*>(Changed)):0;
        Call(0xaa3840,{0,0,0,0,0,b},{P(sync)});
        Show(Word(b+0x2ac));
        Walk(b+0x2a0,[](U id,U p) {
            Show(id);Text(reinterpret_cast<stats32::Text*>(p)->c_str());
            Show(Word(p+0x1c));Show(Word(p+0x20));Show(Word(p+0x24));
            for (U k=Word(p+0x2c);k!=Word(p+0x30);k+=4) Show(Word(k));
        });
        armyresearch32::ClearMap(P(sync),false);
    }
};
} // namespace armyframe
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    armyframe::Check(bvser32::Word(0x1461914)==0x8149f1 && bvser32::Word(0x146e6a0)==0x8854e0);
    return armyframe::Run<armyframe::Original>(argc,argv);
}
