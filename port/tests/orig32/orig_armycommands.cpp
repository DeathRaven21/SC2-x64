#include "army_setup_forms.h"
#include "../armycommands_fixture.h"

namespace armycommands {
struct Driver {
    U sim,side;
    void Execute(const char* line) { Call(0x861fa0,{},{sim,P(line),0,side,0}); }
    void Probe(const char* text) { Run(text); }
    void Trace() {
        for (U i=0;i<2;++i) {
            U a=Word(Word(sim+0x938)+4*i);
            Show(Word(a+0x168));Show(Word(a+0x16c));Show(Word(a+0x170));
            for (U id:{0u,1u}) {
                U item=Call(0x810000,{0,a},{id});
                Verify(item);
                Show(Word(item));Show(Word(item+4));
            }
        }
        for (U p=Word(sim+0xaac);p!=Word(sim+0xab0);p+=28)
            std::printf("[%s] ",reinterpret_cast<char*>(Word(p+24)<16?p+4:Word(p+4)));
    }
};
static void Play(U s,const Trial& t) {
    Call(0x107dd20);Call(0x107de50);
    Word(s+0x954)=0xff;
    *reinterpret_cast<unsigned char*>(s+0x906)=t.Enabled();
    Driver d{s,Word(Word(s+0x938)+4*t.Side())};
    RunCommands(t,d);
    Call(0x10afed0);
    Call(0x10afe60);
}
} // namespace armycommands

int main(int argc,char** argv) {
    return freshscript::ArmyCases<armycommands::Trial>(argc,argv,
        {},armycommands::Play);
}
