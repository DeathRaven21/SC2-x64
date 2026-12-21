#include "fx_instance.h"

namespace fxinstance {
struct Original : Script {
    U type;
    Original() {
        type=bptest::Describe(0x154c5f8,0x44);
        Check(Call(0x735c90)==type && Word(type+28)==0x8a2b90 && Word(type+20)==0x8a2ba0);
        bptest::ReleaseType(type);
        U scratch[26]{};
        Call(0xb5cb00,{0,P(scratch)});
        scratch[0]=Word(type);
        Call(0x8a2cb0,{},{P(scratch)});
        Call(0x8a2b40,{0,0,0,0,P(scratch)});
        Check(scratch[0]==0x131f4a4);
        Call(0x8a2be0);
        Check(Call(0x8a2c50)==0x18e5df4);
        Call(0x8a2c80,{0,0x18e5df4});
        Call(0x8a2c10);
        Check(Call(0x8a2bb0)==0x18e5df4);
        Call(0xb661b0);
    }
    template<class A> void Transfer(A& a,U i,bool read) {
        Bind(a);
        U live[17]{},p=P(live),owner[2]{};
        U target=i%3 ? manager:0;
        U army=i*0x9e3779b9u-1;
        Check(Call(0x73a480,{},{p})==p);
        Check(live[15]==0 && live[16]==~0u && live[13]==p+0x34 && live[14]==live[13]);
        bptest::CheckObject(p,type);
        if (i%5) Attach(p,read ? 0:i);
        live[15]=read ? (target?0:manager):target;
        live[16]=read ? ~army:army;
        if (i%2) Call(0x735e80,{p,manager});
        switch (i%6) {
        case 0:
            if (read) Call(0xb66560,{type,0,0,0,P(&a)},{p,0});
            else Call(0xb66df0,{P(&a),0,0,0,type},{p,0});
            break;
        case 1: Call(read ? 0x8a2b90:0x8a2ba0,{},{P(&a),p,0,0}); break;
        case 2: case 3:
            Call((i%6==2?0x8a2d10:0x8a2d30)+(read?0:16),{p},{P(&a)});
            break;
        default: Call(read ? 0x8a2d50:0x8a2dc0,{P(&a)},{p}); break;
        }
        U aux=read ? (target?0:manager):target;
        if (read) {
            switch ((i/3)%3) {
            case 0: Check(Call(0x8a2e50,{P(owner),P(&a),0,0,0,P(&aux)})==P(&a)); break;
            case 1: Call(0x8a2e90,{P(owner),0,0,0,P(&a),P(&aux)}); break;
            default: Check(Call(0x8a2ec0,{P(owner),0,0,0,P(&a),P(&aux)})==P(&a)); break;
            }
            CheckTable(p,i,i%5!=0);
        } else {
            switch ((i/3)%3) {
            case 0: Check(Call(0x8a2e60,{P(&aux),P(owner)},{P(&a)})==P(&a)); break;
            case 1: Call(0x8a2ea0,{P(&aux),P(owner),0,0,0,P(&a)}); break;
            default: Check(Call(0x8a2f20,{P(owner),aux},{P(&a)})==P(&a)); break;
            }
        }
        Check(aux==target && Call(0x735cf0,{p})==target && live[16]==army);
        Check(live[14]==(i%2 ? manager+8:p+0x34));
        if (i%2) Call(0x735e60,{0,p},{0});
        else Call(0x735c20,{0,p});
        Check(Word(manager+8)==manager+8 && Word(manager+12)==manager+8);
        Check(!state.Top() && !taskcounts32::Count(0x7394a0));
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Writer a(f); Transfer(a,i,false); }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Reader a(f); Transfer(a,i,true); }
    }
};
} // namespace fxinstance
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    fxinstance::Setup();
    Call(0xb661b0);
    int code=anires::Run<fxinstance::Original>(argc>1?std::atoi(argv[1]):512,"fxinstance32.tmp");
    fxinstance::Finish();
    return code;
}
