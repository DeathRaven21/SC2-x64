#include "bvser.h"
#include "console.h"
#include "classic_locale.h"
#include "../econvars_fixture.h"

namespace econvars {
using bvser32::Word;
struct Original {
    Original() {
        console32::SetupCommands();
        for (U entry:{0x108b7e0,0x108bb40,0x108bba0}) Call(entry);
        for (U f=0x108b7f0;f<=0x108ba70;f+=0x40) Call(f);
    }
    ~Original() {
        for (U f=0x10bcd20;f>=0x10bcb40;f-=0x30) Call(f);
        for (U entry:{0x10bcf20,0x10bceb0,0x10bcb20}) Call(entry);
        for (auto* name:names) Check(!console32::FindCommand(name));
        console32::FinishCommands();
    }
    void Describe(const char* name) {
        auto* variable=console32::FindCommand(name);
        Check(variable!=nullptr);
        std::printf("%s [%s]\n",variable->name,variable->help);
    }
    void Values() {
        std::printf("%u %u %d",Word(0x15266df)&255,Word(0x18ca5d4)&255,int(Word(0x1526754)));
        for (U addr:{0x1526758,0x152675c,0x1526760,0x1526764,0x18ca5d8,0x1526768,0x152676c,0x18ca5dc})
            std::printf(" %08x",Word(addr));
        std::puts("");
    }
    void Set(const char* text) { console32::ExecuteCommand(text); }
};
} // namespace econvars

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    return econvars::Run<econvars::Original>(argc,argv);
}
