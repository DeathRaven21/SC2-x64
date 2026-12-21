#include "console.h"
#include "script_state.h"
#include "../simdebug_fixture.h"

namespace simdebug {
struct Army {
    U* table;
    U recon[0xfc/4]{},econ[0x84/4]{},storage[4]{};
    static U __thiscall GetRecon(Army* a) { return P(a->recon); }
    static U __thiscall GetEconomy(Army* a) { return P(a->econ); }
    void Init(U i) {
        static U vt[10]{},db[18]{};
        vt[8]=P(reinterpret_cast<void*>(GetRecon));vt[9]=P(reinterpret_cast<void*>(GetEconomy));
        table=vt;
        db[16]=0x67d640;db[17]=0x67d660;
        recon[0]=P(db);recon[0x40/4]=i<2 ? P(recon):0;recon[0xf8/4]=i!=0;
        econ[0x74/4]=P(storage);
        storage[0]=P(econ);
        for (U j=0;j<3;++j) {
            econ[8+2*j]=40+i+j*2;
            storage[j+1]=Bits(float(20+i+j)+.75f);
        }
    }
    void Trace() {
        Show(recon[0xf8/4]);
        for (U j=2;j<14;++j) Show(econ[j]);
        for (U j=1;j<4;++j) Show(storage[j]);
    }
};

struct Original {
    U sim[0xb70/4]{},ptr[3]{};
    Army armies[3];
    script32::State vm;
    U& Field(U offset) { return sim[offset/4]; }
    Original() {
        Call(0xb7f3f0,{P(sim)+0x58});
        Field(0x954)=0xff;Field(0x8dc)=P(vm.wrapper);
        Field(0x938)=P(ptr);Field(0x93c)=P(ptr+3);
        for (U i=0;i<3;++i) {
            ptr[i]=P(armies+i);
            armies[i].Init(i);
        }
        for (U i=0;i<count;++i) Call(0x1076600+0x70*i);
    }
    ~Original() {
        for (U i=count;i>0;--i) Call(0x10aaf90+0x70*(i-1));
        for (U offset:{0x90c,0x9fc,0xaac}) if (Field(offset)) Call(0xbbc8a0,{},{Field(offset)});
    }
    void CheckCommand(U i) {
        console32::TempText s(names[i]);
        auto command=Call(0x861f70,{},{P(&s)});
        Check(command==0x18dbb9c+0x38*i);
        static constexpr U callbacks[]={0x72a8f0,0x72a970,0x72a990,0x72a9b0,0x72aab0,0x72ab90};
        Check(*reinterpret_cast<U*>(command+12)==callbacks[i]);
    }
    void Run(const char* command,bool cheats,U army) {
        *reinterpret_cast<unsigned char*>(P(sim)+0x906)=cheats;
        Call(0x861fa0,{},{P(sim),P(command),0,army<3 ? ptr[army]:0,0});
    }
    void Trace() {
        for (U p=Field(0xaac);p!=Field(0xab0);p+=sizeof(console32::Text)) {
            std::printf("[%s]",reinterpret_cast<console32::Text*>(p)->c_str());
            Call(0x4034a0,{0,p});
        }
        Field(0xab0)=Field(0xaac);
        for (auto& a:armies) a.Trace();
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(digest)});
        floats::Print(digest);
        Show(vm.Top());
    }
};
} // namespace simdebug

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    Call(0x417a30);Call(0x420030);
    int result=simdebug::Cases<simdebug::Original>(argc,argv);
    console32::FinishCommands();
    return result;
}
