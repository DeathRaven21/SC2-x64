#include "bvser.h"
#include "console.h"
#include "classic_locale.h"
#include "../worldviewvars_fixture.h"

namespace worldviewvars {
using bvser32::Word;
struct Original {
    Original() {
        console32::SetupCommands();
        for (U f=0x1092130;f<=0x1092940;f+=0x30)
            if (f!=0x10921c0 && f!=0x10923a0 && f!=0x1092550 && f!=0x1092580) Call(f);
    }
    ~Original() {
        for (U f=0x10c05e0;f>=0x10c0330;f-=0x10)
            if (f!=0x10c0360 && f!=0x10c0400 && f!=0x10c0490 && f!=0x10c04a0) Call(f);
        for (auto& var:vars) Check(!console32::FindCommand(var.name));
        console32::FinishCommands();
    }
    void Describe(const char* name) {
        auto* variable=console32::FindCommand(name);
        Check(variable!=nullptr);
        std::printf("%s [%s]\n",variable->name,variable->help);
    }
    void Values() {
        for (U addr:{0x152b8e8,0x151de04,0x151de08,0x151de10,0x151de14,0x151de18,
                     0x151de1c,0x151de24,0x151de28,0x151de2c,0x151de30,0x151de34,
                     0x151de38,0x151de40,0x151de44,0x151de48,0x151de4c,0x151de50,
                     0x151de54,0x18cad44,0x151de58,0x151de5c,0x151de64,0x151de68,
                     0x151de6c,0x151de70,0x151de74,0x151de78,0x151de7c})
            std::printf(" %08x",Word(addr));
        for (U addr:{0x18cad40,0x151dc45,0x151dc46,0x151dc47,0x151de0c,0x18cad42,
                     0x18cad43,0x151de0e,0x151de0f,0x151de60,0x18cad48})
            std::printf(" %u",Word(addr)&255);
        std::puts("");
    }
    void Set(const char* text) { console32::ExecuteCommand(text); }
};
} // namespace worldviewvars

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    return worldviewvars::Run<worldviewvars::Original>(argc,argv);
}
