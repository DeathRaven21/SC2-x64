#include "fx_base.h"
#include "effectbp.h"
#include "../fxemitter_fixture.h"

namespace fxemitter {
using namespace bvser32;

struct Original : fxbase::Scene {
    U type,emitter,points,blueprints[3]{};
    Original() {
        U kind=bptest::Describe(0x154ca4c,4);
        Check(Call(0x740c50)==kind && Call(Slot(kind,8),{0,kind})==kind);
        Check(Word(kind+28)==0x7409d0 && Word(kind+20)==0x7409f0);
        for (U f:{0x73f690,0x73f6b0}) {
            U scratch[30]{};
            Call(0x41f430,{},{P(scratch)});
            if (f==0x73f690) Call(f,{0,P(scratch)},{0});
            else Call(f,{0,0,0,0,P(scratch)});
            Check(scratch[0]==0x131f4a4);
        }
        Call(0x73f6d0);
        Check(Call(0x740a10)==0x18dc730);
        Call(0x740620,{0,0x18dc730});
        Call(0x73f700);
        Check(Call(0x7405f0)==0x18dc730);
        type=bptest::Describe(0x154ca6c,0x720);
        bptest::ReleaseType(type);
        Check(Call(0x73d180)==type && Call(0x7405d0)==type);
        Check(Word(type+28)==0x73f890 && Word(type+20)==0x73f8b0);
        U t[26]{};
        Call(0xb5cb00,{0,P(t)});
        t[0]=Word(type);
        Call(0x73f880,{P(t)});
        Call(0x740890,{P(t)});
        Check(t[18]==0x740e00 && t[21]==0x740ea0 && t[20]==0x740e80 && t[23]==0x740f00);
        t[18]=t[20]=t[21]=t[23]=0;
        Call(0x740c30,{P(t)});
        Call(0x740c40,{P(t)});
        for (U i=18;i<24;++i) Check(t[i]==Word(type+4*i));
        Call(0x73f840,{0,0,0,0,P(t)});
        Check(t[0]==0x131f4a4);
        Call(0x73f8f0);
        Check(Call(0x7408b0)==0x18dc744);
        Call(0x7408e0,{0,0x18dc744});
        Call(0x73f920);
        Check(Call(0x73f8c0)==0x18dc744);
        Call(0xb661b0);
        bptest::Constructors(type);
        emitter=Lookup(0x1536498);
        points=Lookup(0x1536e54);
        for (U i=1;i<3;++i) {
            U ref[]{fx32::Make(emitter),emitter};
            Check(Call(0x742140,{},{P(ref)})==ref[0]);
            blueprints[i]=ref[0];
        }
    }
    ~Original() {
        for (U i=1;i<3;++i) fx32::Drop(emitter,blueprints[i]);
    }
    void Assign(U p,Data d) {
        SetBase(p,d);
        Word(p+0x714)=U(d.Type());
        for (U j=0;j<27;++j) {
            U curve=p+0x150+48*j;
            d.Bounds(j).Fill(reinterpret_cast<void*>(curve),4);
            fxvectors::Size(points,curve+16,d.Count(j));
            d.Keys(j).Fill(reinterpret_cast<void*>(Word(curve+16)),3*d.Count(j));
        }
        Word(p+0x660)=blueprints[d.Blueprint()];
        d.Fill(reinterpret_cast<void*>(p+0x664),1);
        Word(p+0x668)=U(d.Pending());
        d.Fill(reinterpret_cast<void*>(p+0x66c),28);
        if (d.Textured()) {
            U texture=fxvectors::New(d.Name().c_str());
            Word(texture+4)=2;
            Word(p+0x6dc)=Word(p+0x6e4)=texture;
        }
        Word(p+0x6e8)=U(d.First());
        Word(p+0x6ec)=U(d.Second());
        Word(p+0x6f0)=U(d.Blend());
        Word(p+0x6f4)=U(d.Z());
        Word(p+0x6f8)=d.Flag0()+256*d.Flag1();
        Word(p+0x6fc)=d.Mask();
        Word(p+0x700)=U(d.Limit());
        Word(p+0x704)=d.FirstTick();
        d.Fill(reinterpret_cast<void*>(p+0x708),3);
        Word(p+0x718)=d.Prepared()+256*d.Visible();
    }
    void Verify(U p,Data d) {
        CheckBase(p,d);
        Check(Word(p+0x714)==U(d.Type()));
        for (U j=0;j<27;++j) {
            U curve=p+0x150+48*j;
            d.Bounds(j).Verify(reinterpret_cast<void*>(curve),4);
            Check((Word(curve+20)-Word(curve+16))==12*d.Count(j));
            d.Keys(j).Verify(reinterpret_cast<void*>(Word(curve+16)),3*d.Count(j));
        }
        Check(Word(p+0x660)==blueprints[d.Blueprint()] && Word(p+0x668)==U(d.Pending()));
        d.Verify(reinterpret_cast<void*>(p+0x664),1);
        d.Verify(reinterpret_cast<void*>(p+0x66c),28);
        U texture=Word(p+0x6dc);
        Check(!Word(p+0x6e0) && Word(p+0x6e4)==texture && bool(texture)==d.Textured());
        if (texture) Check(Word(texture+4)==2 && fxvectors::Name(texture)==d.Name());
        Check(Word(p+0x6e8)==U(d.First()) && Word(p+0x6ec)==U(d.Second()));
        Check(Word(p+0x6f0)==U(d.Blend()) && Word(p+0x6f4)==U(d.Z()));
        Check((Word(p+0x6f8)&65535u)==d.Flag0()+256u*d.Flag1());
        Check(Word(p+0x6fc)==d.Mask() && Word(p+0x700)==U(d.Limit()) && Word(p+0x704)==d.FirstTick());
        d.Verify(reinterpret_cast<void*>(p+0x708),3);
        Check((Word(p+0x718)&65535u)==d.Prepared()+256u*d.Visible());
    }
    template<class A> void Transfer(A& a,Data d,bool read) {
        Begin(a,read);
        for (U i=1;i<3;++i) {
            U ref[]{blueprints[i],emitter};
            if (read) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
        }
        U data[0x720/4]{},p=0,owner[2]{};
        if (!read || !d.Owned()) {
            p=Call(0x73d1e0,{},{P(data)});
            Check(p==P(data) && Word(p)==0x136e14c);
            bptest::CheckObject(p,type);
            for (U j:{0x660,0x664,0x668,0x6fc,0x700,0x704,0x708,0x70c,0x710,0x714}) Check(!Word(p+j));
            Check(!(Word(p+0x718)&65535u) && Word(p+0x6ec)==~0u && Word(p+0x6f0)==3u);
            Check(Word(p+0x66c)==0x3d8f5c29u && Word(p+0x6b0)==0x3f800000 && Word(p+0x6b4)==0x3f800000);
            if (d.Scripted()) Attach(p,read?0:d.i);
            if (read) Assign(p,Data(d.i+13));
            else Assign(p,d);
        }
        switch (d.i%5) {
        case 0:
            if (read) Check(Call(0x74f320,{P(owner),0,0,0,0,P(&a)},{P(&p)})==P(&a));
            else Check(Call(0x74f2c0,{P(owner),p},{P(&a)})==P(&a));
            Check(p && Word(p)==0x136e14c);
            break;
        case 1: Call(read?0x73f890:0x73f8b0,{},{P(&a),p,0,0}); break;
        case 2: case 3:
            if (read) Call(d.i%5==2?0x7411f0:0x7414d0,{p,0,0,0,0,P(&a)});
            else Call(d.i%5==2?0x741200:0x7414e0,{p},{P(&a)});
            break;
        default:
            if (read) Call(0x7418e0,{0,0,0,0,0,P(&a)},{p});
            else Call(0x741bb0,{P(&a)},{p});
            break;
        }
        if (read) Verify(p,d);
        for (U idx=0;idx<2;++idx) {
            auto at=p+(idx?0x66c:0x714);
            if (d.i%2) {
                if (read) Check(Call(idx?0x741eb0:0x741e60,{P(&a)},{at,P(owner)})==P(&a));
                else Check(Call(idx?0x741f60:0x741ef0,{0,0,0,0,0,P(&a)},{at,P(owner)})==P(&a));
            } else {
                if (read) Call(idx?0x742040:0x741fa0,{0,0,0,0,P(&a)},{at,P(owner)});
                else Call(idx?0x742070:0x741fd0,{},{P(&a),at,P(owner)});
            }
        }
        if (read) Verify(p,d);
        U bp=read?blueprints[(d.Blueprint()+1)%3]:Word(p+0x660);
        if (read) {
            if (d.i%3==0) Check(Call(0x741ea0,{P(owner),P(&a),0,0,0,P(&bp)})==P(&a));
            else Call(d.i%3==1?0x742010:0x7420b0,{P(owner),0,0,0,P(&a),P(&bp)});
        } else if (d.i%3==0) Check(Call(0x741f30,{P(&bp),P(owner)},{P(&a)})==P(&a));
        else if (d.i%3==1) Call(0x742020,{P(&bp),P(owner),0,0,0,P(&a)});
        else Check(Call(0x742110,{P(owner),bp},{P(&a)})==P(&a));
        Check(bp==blueprints[d.Blueprint()]);
        if (read && d.Owned()) Call(0x740e80,{},{p});
        else Call(0x73f5a0,{},{p});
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
} // namespace fxemitter

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    fxbase::Setup();
    for (auto f:{0x10655e0,0x1065600,0x1066f80,0x1066fa0,0x1068c90,0x1068cb0,
                 0x1068cf0,0x1068d10,0x1068d30,0x1068d50,0x1068840,0x1068880,
                 0x10671e0,0x10651f0,0x1065210,0x1065250,0x1065270,0x10652b0,0x10652d0,
                 0x1065310,0x1065330,0x1065370,0x1065390,0x1077430,0x1077450,0x1077490,0x10774b0}) Call(f);
    Call(0xb661b0);
    int code=anires::Run<fxemitter::Original>(argc>1?std::atoi(argv[1]):512,"fxemitter32.tmp");
    for (auto f:{0x10abfb0,0x10abf50,0x10abf20,0x10abf10,0x109ac20,0x109abc0,
                 0x109ab90,0x109ab80,0x109ab50,0x109ab40,0x109ab10,0x109aab0,0x109aa80,0x109aa70,
                 0x109e7e0,0x109e720,0x109f1c0,0x109f160,0x109f130,0x109f100,0x109f0a0,0x109f040,
                 0x109f010,0x109efb0,0x109c520,0x109c4c0,0x109af50,0x109aef0}) Call(f);
    fxbase::Finish();
    return code;
}
