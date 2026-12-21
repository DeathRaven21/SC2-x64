#include "brain_life.h"
#include "../personality_fixture.h"

namespace personality {
using namespace aibrain32;
struct Original {
    script32::State vm;
    U sim[0xb00/4]{},army[0x310/4]{},vt[8]{};
    U brain[0xf8/4]{};
    static U __thiscall GetSim(U p) { return Word(p+4); }
    explicit Original(U i) {
        Apply(vm);
        blueprint32::Run(vm,"i="+std::to_string(i)+"\n"+init);
        sim[0x8dc/4]=P(vm.wrapper);
        vt[1]=P(reinterpret_cast<void*>(GetSim));
        army[0]=P(vt);army[1]=P(sim);
        brainlife32::Construct(P(brain),P(army));
        U p=brain[0x3c/4];
        Word(p+0x178)=floats::Bits(Weight(i));
        Set(vm.Get(),reinterpret_cast<U*>(p+0x20),"owner");
        Set(vm.Get(),brain+0x20/4,"wrong");
    }
    void RunProbe() { blueprint32::Run(vm,probe); }
    U Number(const char* key) {
        Call(0x46f8c0,{},{vm.Get(),P(key)});
        U top=Word(vm.Get()+0x20);
        Check(Word(top-8)==3);
        U value=Word(top-4);
        Call(0x426690,{},{vm.Get(),1});
        return value;
    }
    void Expire() {
        brainlife32::ReleaseBrain(P(brain));
        std::puts(Result(vm).c_str());
    }
};
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace personality;
    brainlife32::Register();
    Call(0x106ec90);
    for (U f=0x106ecb0;f<=0x106eed0;f+=16) Call(f);
    for (U f=Word(0x152933c);f;f=Word(f+16)) {
        auto* category=reinterpret_cast<char*>(Word(f+8));
        if (std::strcmp(category,"CAiPersonality")) break;
        std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(f+4)),category,
                    reinterpret_cast<char*>(Word(f+12)));
    }
    return Cases<Original>(argc,argv);
}
