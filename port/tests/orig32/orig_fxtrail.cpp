#include "fx_base.h"
#include "effectbp.h"
#include "../fxtrail_fixture.h"

namespace fxtrail {
using namespace bvser32;

struct Original : fxbase::Scene {
    U type,trail,blueprints[3]{};
    Original() {
        type=bptest::Describe(0x154d6c0,0x178);
        bptest::ReleaseType(type);
        Check(Call(0x756b10)==type && Call(0x757b30)==type);
        Check(Word(type+28)==0x7578d0 && Word(type+20)==0x7578e0);
        U t[26]{};
        Call(0xb5cb00,{0,P(t)});
        t[0]=Word(type);
        Call(0x7578c0,{P(t)});
        Call(0x757b50,{P(t)});
        Check(t[18]==0x757bf0 && t[21]==0x757c90 && t[20]==0x757c70 && t[23]==0x757cf0);
        t[18]=t[20]=t[21]=t[23]=0;
        Call(0x757bd0,{P(t)});
        Call(0x757be0,{P(t)});
        for (U i=18;i<24;++i) Check(t[i]==Word(type+4*i));
        Call(0x757880,{0,0,0,0,P(t)});
        Check(t[0]==0x131f4a4);
        Call(0x757920);
        Check(Call(0x757b70)==0x18dcd14);
        Call(0x757ba0,{0,0x18dcd14});
        Call(0x757950);
        Check(Call(0x7578f0)==0x18dcd14);
        Call(0xb661b0);
        bptest::Constructors(type);
        trail=Lookup(0x1536474);
        Check(Call(0x55c190)==trail);
        for (U i=1;i<3;++i) {
            U ref[]{fx32::Make(trail),trail};
            Check(Call(0x7582c0,{},{P(ref)})==ref[0]);
            blueprints[i]=ref[0];
        }
    }
    ~Original() {
        for (U i=1;i<3;++i) fx32::Drop(trail,blueprints[i]);
    }
    void Assign(U p,Data d) {
        SetBase(p,d);
        Word(p+0x150)=blueprints[d.Blueprint()];
        Word(p+0x154)=U(d.Pending());
        d.Fill(reinterpret_cast<void*>(p+0x158),3);
        Word(p+0x164)=d.FirstTick();
        d.Fill(reinterpret_cast<void*>(p+0x168),3);
        Word(p+0x174)=d.Direction()+256*d.Visible();
    }
    void Verify(U p,Data d) {
        CheckBase(p,d);
        Check(Word(p+0x150)==blueprints[d.Blueprint()] && Word(p+0x154)==U(d.Pending()));
        d.Verify(reinterpret_cast<void*>(p+0x158),3);
        Check(Word(p+0x164)==d.FirstTick());
        d.Verify(reinterpret_cast<void*>(p+0x168),3);
        Check((Word(p+0x174)&65535u)==d.Direction()+256u*d.Visible());
    }
    template<class A> void Transfer(A& a,Data d,bool read) {
        Begin(a,read);
        for (U i=1;i<3;++i) {
            U ref[]{blueprints[i],trail};
            if (read) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
        }
        U data[0x178/4]{},p=0,owner[2]{};
        if (!read || !d.Owned()) {
            p=Call(0x756b70,{0,0,0,0,P(data)});
            Check(p==P(data) && Word(p)==0x1370e84);
            bptest::CheckObject(p,type);
            for (U j=0x150;j<0x168;j+=4) Check(!Word(p+j));
            Check(!(Word(p+0x174)&65535u));
            if (d.Scripted()) Attach(p,read?0:d.i);
            if (read) Assign(p,Data(d.i+13));
            else Assign(p,d);
        }
        switch (d.i%5) {
        case 0:
            if (read) Check(Call(0x74f320,{P(owner),0,0,0,0,P(&a)},{P(&p)})==P(&a));
            else Check(Call(0x74f2c0,{P(owner),p},{P(&a)})==P(&a));
            Check(p && Word(p)==0x1370e84);
            break;
        case 1: Call(read?0x7578d0:0x7578e0,{},{P(&a),p,0,0}); break;
        case 2: Call(read?0x757d60:0x757d70,{p},{P(&a)}); break;
        case 3: Call(read?0x757db0:0x757dc0,{p},{P(&a)}); break;
        default: Call(read?0x757f80:0x758090,{P(&a)},{p}); break;
        }
        if (read) Verify(p,d);
        U bp=read?blueprints[(d.Blueprint()+1)%3]:Word(p+0x150);
        if (read) {
            if (d.i%3==0) Check(Call(0x7581c0,{P(owner),P(&a),0,0,0,P(&bp)})==P(&a));
            else Call(d.i%3==1?0x758200:0x758230,{P(owner),0,0,0,P(&a),P(&bp)});
        } else if (d.i%3==0) Check(Call(0x7581d0,{P(&bp),P(owner)},{P(&a)})==P(&a));
        else if (d.i%3==1) Call(0x758210,{P(&bp),P(owner),0,0,0,P(&a)});
        else Check(Call(0x758290,{P(owner),bp},{P(&a)})==P(&a));
        Check(bp==blueprints[d.Blueprint()]);
        if (read && d.Owned()) Call(0x757c70,{},{p});
        else Call(0x757760,{p});
        Check(!Word(unit.Entity()+4) && !Word(plain.Obj()+4) && !state.Top());
        Check(!taskcounts32::Count(0x7394a0));
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Writer a(f); Transfer(a,Data(i),false); }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Reader a(f); Transfer(a,Data(i),true); }
    }
};
} // namespace fxtrail

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    fxbase::Setup();
    for (auto f:{0x10655e0,0x1065600,0x1068840,0x1068860,0x1077a80,0x1077aa0}) Call(f);
    Call(0xb661b0);
    int code=anires::Run<fxtrail::Original>(argc>1?std::atoi(argv[1]):512,"fxtrail32.tmp");
    for (auto f:{0x10ac4b0,0x10ac450,0x109e780,0x109e720,0x109af50,0x109aef0}) Call(f);
    fxbase::Finish();
    return code;
}
