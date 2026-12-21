#include "fx_base.h"

namespace fxbase {
struct Original : Scene {
    U type;
    Original() {
        type=bptest::Describe(0x154c614,0x150);
        bptest::ReleaseType(type);
        Check(Call(0x7393b0)==type && Word(type+28)==0x73aef0 && Word(type+20)==0x73af00);
        U scratch[26]{};
        Call(0xb5cb00,{0,P(scratch)});
        scratch[0]=Word(type);
        Call(0x73c0f0,{},{P(scratch)});
        Call(0x73aea0,{0,0,0,0,P(scratch)});
        Check(scratch[0]==0x131f4a4);
        Call(0x73af50);
        Check(Call(0x73b8f0)==0x18dc69c);
        Call(0x73b920,{0,0x18dc69c});
        Call(0x73af80);
        Check(Call(0x73af20)==0x18dc69c);
        Call(0xb661b0);
    }
    template<class A> void Transfer(A& a,Record d,bool read) {
        Begin(a,read);
        U data[0x150/4]{},p=P(data),owner[2]{},identity[16]{};
        Check(Call(0x73a620,{},{p})==p);
        bptest::CheckObject(p,Lookup(0x154c5f8));
        Call(0x73cfa0,{P(identity)});
        Check(!std::memcmp(identity,data+0x38,sizeof(identity)));
        Check(!Word(p+0x120) && Word(p+0x128)==~0u && Word(p+0x12c)==~0u);
        Check(Word(p+0x48)==Word(p+0x4c) && Word(p+0xc0)==Word(p+0xc4));
        if (d.Scripted()) Attach(p,read?0:d.i);
        if (read && d.i%4) SetBase(p,{d.i+13});
        if (!read) SetBase(p,d);
        switch (d.i%5) {
        case 0:
            if (read) Call(0xb66560,{type,0,0,0,P(&a)},{p,P(owner)});
            else Call(0xb66df0,{P(&a),0,0,0,type},{p,P(owner)});
            break;
        case 1: Call(read?0x73aef0:0x73af00,{},{P(&a),p,0,0}); break;
        case 2: case 3:
            if (read) Call(d.i%5==2?0x73c150:0x73c6d0,{P(&a),p});
            else Call(d.i%5==2?0x73c160:0x73c6e0,{p,0,0,0,0,P(&a)});
            break;
        default:
            if (read) Call(0x73c8d0,{P(&a),p});
            else Call(0x73ca00,{0,0,0,0,0,P(&a)},{p});
            break;
        }
        // Repeat base and matrix by themselves through both typed adapters.
        for (U part=0;part<2;++part) {
            U target=p+(part?0xe0:0);
            if (d.i%2) {
                if (read) Check(Call(part?0x73cc10:0x73cb50,{P(&a)},{target,P(owner)})==P(&a));
                else Check(Call(part?0x73cd10:0x73cc50,{0,0,0,0,0,P(&a)},{target,P(owner)})==P(&a));
            } else {
                if (read) Call(part?0x73cea0:0x73cd50,{0,0,0,0,P(&a)},{target,P(owner)});
                else Call(part?0x73ced0:0x73cd80,{},{P(&a),target,P(owner)});
            }
        }
        if (read) CheckBase(p,d);
        if (d.i%2) Call(0x73a6f0,{0,p},{0});
        else Call(0x7373f0,{},{p});
        Check(!Word(unit.Entity()+4) && !Word(plain.Obj()+4) && !state.Top());
        Check(!taskcounts32::Count(0x7394a0));
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Writer a(f); Transfer(a,{i},false); }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Reader a(f); Transfer(a,{i},true); }
    }
};
} // namespace fxbase

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    fxbase::Setup();
    Call(0xb661b0);
    int code=anires::Run<fxbase::Original>(argc>1?std::atoi(argv[1]):512,"fxbase32.tmp");
    fxbase::Finish();
    return code;
}
