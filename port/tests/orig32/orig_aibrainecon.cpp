#include "ai_brain_lua.h"
#include "../aibrainecon_fixture.h"

namespace aibrainecon {
using namespace aibrain32;
struct Original {
    script32::State vm;
    Sim sim;
    Brain brain;
    Army army{brain,sim};
    U list[2]{0,P(&army)};
    U data[33]{},p=P(data);
    unsigned short samples[width*height]{};
    U heights[3]{P(samples),width,height};
    U map[0x1578/4]{P(heights)};

    Original() {
        Apply(vm);
        blueprint32::Run(vm,setup);
        brain.Attach(vm,"brain");
        sim.data[0x938/4]=P(list);
        sim.data[0x93c/4]=P(list+2);
        sim.data[0x8d0/4]=P(map);
        for (U i=0;i<width*height;++i) samples[i]=(i*2701u)&0xffff;
        U empty[33]{};
        Check(Call(0x8a2f60,{P(empty)})==P(empty));
        Check(!empty[0] && empty[1]==~0u && !empty[29] && (empty[30]&255)==1);
        for (int i=2;i<30;++i) Check(!empty[i]);
        Check(empty[31]==P(empty+31) && empty[32]==P(empty+31));
        Call(0x8a3000,{P(empty+31)});
        Call(0x8a31b0,{0,P(empty)});
        Check(Call(0x8a3020,{0,1},{p,P(&sim),Bits(initial.v[0]),Bits(initial.v[1]),Bits(initial.v[2])})==p);
        Check(data[0]==P(&sim) && data[1]==1 && Word(data[29])==p);
        army.economy=p;
        U storage[4]{};
        Check(Call(0x8a4e50,{P(&initial),p,0,0,P(storage)})==P(storage));
        Check(data[8]==1000000127 && data[10]==1000000254 && data[12]==1000000045);
        Call(0x8a4e80,{P(storage)});
        Check(data[8]==1000000000 && data[10]==1000000000 && data[12]==1000000000);
    }
    ~Original() { Call(0x8a31b0,{0,p}); }
    void Prepare(U i,const Value* values) {
        std::memcpy(data+17,&values[0],12);
        std::memcpy(data+23,&values[1],12);
        std::memcpy(data+26,&values[2],12);
        map[0x1534/4]=U(i%8!=0);
        map[0x1538/4]=Bits(float(i%513));
    }
    void Execute(const std::string& code,bool missing) {
        army.economy=missing ? 0 : p;
        blueprint32::Run(vm,code);
        army.economy=p;
    }
    U Read(const char* name) const {
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P(name)});
        U top=Word(L+0x20);
        Check(Word(top-8)==3);
        U result=Word(top-4);
        Call(0x426690,{},{L,1});
        return result;
    }
    void Storage(Value v) { Call(0x8a34f0,{p,0,0,0,0,P(&v)}); }
    void Refund(Value v,bool built) { Call(0x8a3260,{p},{P(&v),U(built)}); }
    void Extra(U i,Value v,U n) {
        Call(0x8a31f0,{p,P(&v)},{U(i&1)});
        Call(0x8a34b0,{p,P(&v)});
        Call(0x8a33a0,{i%3,p},{n,~n});
    }
    Value Take(Value v) {
        Value out{};
        Check(Call(0x8a33c0,{0,P(&v),p,0,0,P(&out)})==P(&out));
        return out;
    }
    void Save() {
        for (int i=2;i<29;++i) Print(data[i]);
        U storage=Call(0x8a34e0,{p});
        Check(storage==data[29]+4);
        for (U i=0;i<3;++i) Print(Word(storage+4*i));
        Print(data[30]&255u);
        for (auto key:stats) {
            U item=Call(0x64f9a0,{},{P(army.stats.data),P(key),0});
            Print(item ? Word(item+0x90) : 0u);
            Print(item ? Word(item+0x24) : 0u);
        }
        std::puts("");
    }
};
} // namespace aibrainecon
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    Call(0x106be30);
    aibrain32::Bind(0x106d000,0x106d050);
    aibrain32::Bind(0x106d230,0x106d2a0);
    aibrain32::Describe();
    return aibrainecon::Run<aibrainecon::Original>(argc,argv);
}
