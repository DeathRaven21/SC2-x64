#include "console.h"
#include "script_state.h"
#include "../physcommands_fixture.h"

namespace physcommands {
struct Original {
    U sim[0xb70/4]{},prev=0;
    float params[5]{0,-4.9f,0,.988f,0};
    script32::State vm;
    U& Field(U offset) { return sim[offset/4]; }

    Original() {
        Call(0xb7f3f0,{P(sim)+0x58});
        Field(0x954)=0xff;
        Field(0xab8)=P(params);
        prev=Call(0xecd710,{},{vm.Get()});
        Call(0xecd720,{},{vm.Get(),P(sim)});
        for (U f:{0x1079190,0x1079210,0x1079290,0x10791d0,0x1079250,0x10792d0,0x107fdf0}) Call(f);
        for (U p=*reinterpret_cast<U*>(0x152933c);p;) {
            auto* entry=reinterpret_cast<U*>(p);
            for (int j=1;j<=3;++j) std::printf("[%s]",reinterpret_cast<const char*>(entry[j]));
            p=entry[4];
        }
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
    }
    ~Original() {
        Call(0xecd720,{},{vm.Get(),prev});
        for (U f:{0x10ad850,0x10ad7e0,0x10ad770}) Call(f);
        for (U offset:{0x90c,0x9fc,0xaac}) if (Field(offset)) Call(0xbbc8a0,{},{Field(offset)});
    }
    void Execute(const char* cmd,bool cheats) {
        *reinterpret_cast<unsigned char*>(P(sim)+0x906)=cheats;
        Call(0x861fa0,{},{P(sim),P(cmd),0,0,0});
    }
    void Script(const char* text) { Check(!vm.Run(text)); }
    void Trace() {
        for (U p=Field(0xaac);p!=Field(0xab0);p+=sizeof(console32::Text)) {
            std::printf("[%s]",reinterpret_cast<console32::Text*>(p)->c_str());
            Call(0x4034a0,{0,p});
        }
        Field(0xab0)=Field(0xaac);
        floats::Print(params);
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(digest)});
        floats::Print(digest);
    }
};
} // namespace physcommands
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    int result=physcommands::Cases<physcommands::Original>(argc,argv);
    console32::FinishCommands();
    return result;
}
