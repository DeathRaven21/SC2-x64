#include "console.h"
#include "classic_locale.h"
#include "../objectivevars_fixture.h"

namespace objectivevars {
struct Original {
    Original() {
        console32::SetupCommands();
        for (U i=0;i<3;++i) {
            Call(0x1091220+i*0x30);
            auto* cmd=console32::FindCommand(names[i]);
            if (!cmd || cmd->value!=0x151df94+i*4) std::abort();
        }
    }
    ~Original() {
        for (int i=2;i>=0;--i) {
            Call(0x10bfea0+i*0x10);
            if (console32::FindCommand(names[i])) std::abort();
        }
        console32::FinishCommands();
    }
    void Describe(const char* key) {
        auto* cmd=console32::FindCommand(key);
        std::printf("%s %s\n",cmd->name,cmd->help);
    }
    void Execute(const char* line) { console32::ExecuteCommand(line); }
    void Dump() {
        auto* values=reinterpret_cast<const U*>(0x151df94);
        std::printf("%08x %08x %08x\n",values[0],values[1],values[2]);
    }
};
} // namespace objectivevars
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return objectivevars::Run<objectivevars::Original>(argc,argv);
}