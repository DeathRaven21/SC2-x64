#include "skirmish_types.h"
#include "../skirmishtypes_fixture.h"

namespace skirmishtypes {
using bvser32::Word;
using bvser32::Lookup;
using skirmish32::Condition;
using skirmish32::Event;
static U types[6];

struct Original {
    rules32::Rules rules{0x70};
    Condition c{};
    Event e{};
    Original() {
        skirmish32::Init(0,P(&c));
        skirmish32::Init(2,P(&e));
    }
    ~Original() {
        skirmish32::Drop(0,P(&c));
        skirmish32::Drop(2,P(&e));
    }
    static void Setup() {
        skirmish32::RegisterTypes();
        for (U f:{0x57b9c0,0x57b9f0,0x57f4f0,0x57ba20,0x57d960,0x57d990,0x5800b0,0x57d9c0}) Call(f);
        const U fields[]={0x57b900,0x57cbb0,0x57d880,0x57e850,0x57ea30,0x57ebe0};
        const U drop[]={0x57b8c0,0x57cb70,0x57d840,0x57e810,0x57e9f0,0x57eba0};
        for (U k=0;k<6;++k) {
            U t=types[k]=bptest::Describe(skirmish32::descriptors[k],skirmish32::sizes[k]);
            bptest::ReleaseType(t);
            U raw[26]{};
            Call(0xb5cb00,{0,P(raw)});
            Call(fields[k],{P(raw)});
            Check(raw[16]-raw[15]==Word(t+64)-Word(t+60));
            Call(drop[k],{0,0,0,0,P(raw)});
            if (k!=0 && k!=2) continue;
            Call(k ? 0x580090:0x57f4d0,{P(raw)});
            for (int j=18;j<24;++j) Check(raw[j]==Word(t+j*4));
            alignas(8) U buffer[56]{};
            U ref[2]{};
            for (int mode=0;mode<3;++mode) {
                if (mode==0) Call(raw[18],{},{P(ref)});
                else Call(raw[21],{},{P(ref),mode==1 ? P(buffer):0});
                Check(ref[1]==t && (mode==0 || ref[0]==(mode==1 ? P(buffer):0)));
                if (ref[0]) {
                    if (!k) bptest::CheckObject(ref[0],t);
                    Call(mode ? raw[23]:raw[20],{},{ref[0]});
                }
            }
            Call(raw[20],{},{0});
        }
        Check(Call(0x57f250)==types[0]);
        for (auto row:std::initializer_list<std::pair<U,U>>{{0x5895b0,0x1538fd0},{0x5895d0,0x1538ffc},
              {0x589610,0x1539028},{0x5896b0,0x15390e8},{0x5896d0,0x1539110},{0x5905b0,0x1539198}})
            Check(Call(row.first)==Lookup(row.second));
        Call(0x57d740);
    }
    static void Finish() {
        for (U f:{0x10a02f0,0x10a0290,0x10a0230,0x10a0080,0x10a0020,0x109fe40,
                  0x109fc60,0x109fc00,0x109fbe0}) Call(f);
        for (U t:types) Check(Word(t)==0x131f4a4);
    }
    void Test(bptest::Environment& vm,U k) {
        alignas(8) U tmp[56]{};
        U p=k==0 ? P(&c):k==2 ? P(&e):P(tmp);
        if (p==P(tmp)) skirmish32::Init(k,p);
        if (k==3) Check(!tmp[4]);
        auto ok=vm.Apply(p,types[k]);
        std::printf("%d ",ok);
        bptest::Print(vm.Snapshot(p,types[k]),false);
        if (p==P(tmp)) skirmish32::Drop(k,p);
    }
    void Seed(U i) {
        if (i&1) c.set1.helper=P(&rules);
        if (i&2) c.set2.helper=P(&rules);
        for (U j=0;j<i%7;++j) {
            c.set1.Add(32*j+3);
            c.set2.Add(300-47*j);
        }
    }
    void Save(FILE* file,int version) {
        bvser32::Writer out(file);
        rules.Bind(out);
        U w=P(&out);
        U obj[]={P(&c.kind),P(&c.set2),P(&e.event),P(&e.repeat),P(&e.kind),P(&e.alliance)};
        U typed[]={0x58f520,0x58f560,0x58f820,0x58f860,0x58f8a0,0x58f8e0};
        U write[]={0x5901f0,0x590260,0x590420,0x590490,0x590500,0x590570};
        for (int j=0;j<6;++j) {
            Check(Call(typed[j],{0,0,0,0,0,w},{obj[j],0})==w);
            Call(write[j],{},{w,obj[j],0});
        }
        Check(Call(0x587c90,{0,0,0,0,0,w},{P(&c),0})==w);
        Check(Call(0x587f10,{0,0,0,0,0,w},{P(&e),0})==w);
        Call(0x5897e0,{},{w,P(&c),0});
        Call(0x5899a0,{},{w,P(&e),0});
        Call(0x57b9a0,{},{w,P(&c),U(version),0});
        Call(0x57d940,{},{w,P(&e),U(version),0});
    }
    void Load(FILE* file,int version,bptest::Environment& vm) {
        bvser32::Reader in(file);
        rules.Bind(in);
        U r=P(&in);
        Condition a{};
        Event b{};
        skirmish32::Init(0,P(&a));
        skirmish32::Init(2,P(&b));
        U obj[]={P(&a.kind),P(&a.set2),P(&b.event),P(&b.repeat),P(&b.kind),P(&b.alliance)};
        U typed[]={0x58f4a0,0x58f4e0,0x58f720,0x58f760,0x58f7a0,0x58f7e0};
        U read[]={0x5901c0,0x590230,0x5903f0,0x590460,0x5904d0,0x590540};
        for (int j=0;j<6;++j) {
            Check(Call(typed[j],{r},{obj[j],0})==r);
            Call(read[j],{0,0,0,0,r},{obj[j],0});
        }
        Check(Call(0x587c40,{r},{P(&a),0})==r);
        Check(Call(0x587ec0,{r},{P(&b),0})==r);
        Call(0x5897b0,{0,0,0,0,r},{P(&a),0});
        Call(0x589970,{0,0,0,0,r},{P(&b),0});
        Check(a.set1.helper==c.set1.helper && a.set2.helper==c.set2.helper);
        for (auto item:{std::pair{&a.set1,&c.set1},std::pair{&a.set2,&c.set2}})
            Check((Call(0x401900,{P(&item.first->first),P(&item.second->first)})&255)!=0);
        bptest::Print(vm.Snapshot(P(&a),types[0]),false);
        bptest::Print(vm.Snapshot(P(&b),types[2]),false);
        Call(0x405770,{0,P(&b.resource)},{P("prior"),5});
        Call(0x57b990,{},{r,P(&a),U(version),0});
        Call(0x57d920,{},{r,P(&b),U(version),0});
        bptest::Print(vm.Snapshot(P(&b),types[2]),false);
        skirmish32::Drop(0,P(&a));
        skirmish32::Drop(2,P(&b));
    }
};
} // namespace skirmishtypes

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return skirmishtypes::Run<skirmishtypes::Original>(argc,argv,"skirmishtypes32.tmp");
}
