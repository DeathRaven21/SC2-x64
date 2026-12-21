#include "skirmish_bp.h"
#include "../skirmishbp_fixture.h"

namespace skirmishbp {
using namespace skirmish32;
void Setup(bool binary) {
    abilityvec::RegisterVectors();
    for (U f:{
        0x57bf60,0x57bfb0,0x57f950,0x57bfe0,
        0x57c070,0x57c0a0,0x57f9b0,0x57c0d0,
        0x57c220,0x57c250,0x57fa10,0x57c280,
        0x57c7b0,0x57c800,0x57fa70,0x57c830,
        0x57c8c0,0x57c8f0,0x57fad0,0x57c920,
        0x57ce60,0x57ceb0,0x57ff10,0x57cee0,
        0x57cf70,0x57cfa0,0x57ff70,0x57cfd0,
        0x57d3b0,0x57d400,0x57ffd0,0x57d430,
        0x57d4c0,0x57d4f0,0x580030,0x57d520,
        0x57df10,0x57df60,0x580300,0x57df90,
        0x57e020,0x57e050,0x580360,0x57e080,
        0x57e460,0x57e4b0,0x5803c0,0x57e4e0,
        0x57e570,0x57e5a0,0x580420,0x57e5d0,
        0x57efc0,0x57f010,0x580a10,0x57f040,
        0x57f0d0,0x57f100,0x580a70,0x57f130
    }) Call(f);
    RegisterBlueprints();
    if (binary) return;
    for (auto row:std::initializer_list<std::pair<U,U>>{{0x589630,0x1539058},{0x589650,0x1539088},
            {0x589670,0x15390b8},{0x589710,0x1539140},{0x589730,0x153916c}})
        Check(Call(row.first)==Lookup(row.second));
    for (auto& ops:blueprints) {
        U t=bptest::Describe(ops.desc,ops.size);
        bptest::ReleaseType(t);
        U raw[26]{};
        Call(0xb5cb00,{0,P(raw)});
        Call(ops.fields,{P(raw)});
        U base=Word(Word(t+0x2c)+4);
        Check((raw[16]-raw[15])+(Word(base+64)-Word(base+60))==Word(t+64)-Word(t+60));
        Call(ops.dispose,{0,0,0,0,P(raw)});
        Check(!raw[15]);
    }
}
static U Create(U type,rules32::Rules& rules) {
    U i=0;
    while (i<7 && bpTypes[i]!=type) ++i;
    Check(i<7);
    reftest::Text id;
    id.assign("initial",7);
    U obj=P(std::calloc(1,Word(type+8)));
    Check(Call(blueprints[i].ctor,{0,P(&id)},{obj,P(&rules)})==obj);
    Check(Word(obj+4)==P(&rules) && Word(obj+0x1c)==7);
    bptest::CheckObject(obj,type);
    if (i<4) for (U j=0;j<4;++j)
        Check(Call(Slot(obj,4+j),{0,obj})==((!j || j==i) ? obj:0));
    return obj;
}
static category32::Category* __thiscall ParseCategory(rules32::Rules* rules,category32::Category* out,const char* text) {
    U n=Parse(text);
    out->Init();
    out->helper=P(rules);
    out->Add(n);
    out->Add(n+150);
    return out;
}
static U mutex[2]{};
static U* __thiscall GetMutex(rules32::Rules*) { ++locks; return mutex; }

std::string Apply(Environment& env,Environment& dest,U k) {
    rules32::Rules rules(blueprints[k].slot);
    rules.vt[0xcc/4]=P(reinterpret_cast<void*>(ParseCategory));
    rules.vt[0xdc/4]=P(reinterpret_cast<void*>(GetMutex));
    U t=bpTypes[k],obj=Create(t,rules),input[5]{};
    Call(0x46f450,{0,P(input)},{P(env.vm.wrapper),U(-1)});
    auto result=bpdata::U32(env.Apply(obj,t));
    Call(Slot(obj,3),{0,obj});
    trace.clear();
    if (k<4) {
        Call(0x57bbb0,{},{obj,P(&rules)});
        for (U group=Word(obj+0xa8);group!=Word(obj+0xac);group+=16)
            for (U p=Word(group+4);p!=Word(group+8);p+=sizeof(Condition)) {
                auto& c=*reinterpret_cast<Condition*>(p);
                for (auto* set:{&c.set1,&c.set2})
                    Category(set->helper==P(&rules),Call(0x4012e0,{},{P(&set->first)}));
            }
    }
    if (k==4) {
        Call(0x57db90,{0,P(input),0,0,0,obj});
        U target[5]{};
        Call(0x46f3c0,{0,P(target)},{P(dest.vm.wrapper)});
        locks=0;
        Call(0x57dc70,{0,0,0,0,P(target),obj});
        Check(locks==1 && !mutex[0]);
        if (target[0]) {
            Call(0x4267e0,{0,P(target)});
            trace+=bpdata::Export(dest.L,-1);
            Call(0x426690,{},{dest.L,1});
        }
        Release(target);
    }
    Release(input);
    result+=env.Snapshot(obj,t);
    // The Form and Base deleting destructors inline their cleanup instead
    // of calling the separate non-deleting entry. Exercise both paths.
    if (k==3 || k==5) {
        if (k==3) Call(0x57d1c0,{obj});
        else Call(0x57e270,{0,0,0,0,obj});
        std::free(reinterpret_cast<void*>(obj));
    } else Call(Slot(obj,2),{0,obj},{1});
    return result+trace;
}
static void ItemFields(int n) {
    Environment env;
    auto* f=std::fopen("skirmishbp32.tmp","w+b");
    Check(f);
    U t=bpTypes[0];
    rules32::Rules rules(0x70);
    rules.vt[0xcc/4]=P(reinterpret_cast<void*>(ParseCategory));
    constexpr U offset[]={0x68,0x94,0xa4};
    {
        bvser32::Writer out(f);
        rules.Bind(out);
        constexpr U typed[]={0x58f660,0x58f6a0,0x58f6e0};
        constexpr U write[]={0x5902d0,0x590340,0x5903b0};
        for (int i=0;i<n;++i) {
            U obj=Create(t,rules);
            env.Synthetic(Input(i,0));
            Check(env.Apply(obj,t));
            trace.clear();
            Call(0x57bbb0,{},{obj,P(&rules)});
            for (int j=0;j<3;++j) {
                Check(Call(typed[j],{0,0,0,0,0,P(&out)},{obj+offset[j],0})==P(&out));
                Call(write[j],{},{P(&out),obj+offset[j],0});
            }
            out.Write(t,reinterpret_cast<void*>(obj));
            Call(Slot(obj,2),{0,obj},{1});
        }
    }
    DumpArchive(f);
    {
        bvser32::Reader in(f);
        rules.Bind(in);
        constexpr U typed[]={0x58f5a0,0x58f5e0,0x58f620};
        constexpr U read[]={0x5902a0,0x590310,0x590380};
        U obj=Create(t,rules);
        for (int i=0;i<n;++i) {
            for (int j=0;j<3;++j) {
                Check(Call(typed[j],{P(&in)},{obj+offset[j],0})==P(&in));
                Call(read[j],{0,0,0,0,P(&in)},{obj+offset[j],0});
            }
            in.Read(t,reinterpret_cast<void*>(obj));
            Check(Word(obj+0x1c)==7);
            for (U group=Word(obj+0xa8);group!=Word(obj+0xac);group+=16)
                for (U p=Word(group+4);p!=Word(group+8);p+=sizeof(Condition)) {
                    auto& c=*reinterpret_cast<Condition*>(p);
                    Check((c.set1.helper==P(&rules))==bool(c.category1.size));
                    Check((c.set2.helper==P(&rules))==bool(c.category2.size));
                }
            bptest::Print(env.Snapshot(obj,t),false);
        }
        Call(Slot(obj,2),{0,obj},{1});
    }
    Check(std::fgetc(f)==EOF);
    std::fclose(f);
    std::remove("skirmishbp32.tmp");
}
void Archive(int n) {
    ItemFields(n);
    for (U i=0;i<7;++i) {
        catalogtest::Driver driver(bpTypes[i],blueprints[i].slot,Create);
        catalogtest::Run(driver,n,false,"skirmishbp32.tmp");
    }
}
void Finish() {
    EndBlueprints();
    abilityvec::EndVectors();
}
} // namespace skirmishbp

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return skirmishbp::Run(argc,argv);
}
