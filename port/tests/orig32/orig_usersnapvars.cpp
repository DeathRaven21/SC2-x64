#include "bvser.h"
#include "console.h"
#include "classic_locale.h"
#include "../usersnapvars_fixture.h"

namespace usersnapvars {
using bvser32::Word;
struct Original {
    Original() {
        console32::SetupCommands();
        for (U entry:{0x108d940,0x108e190,0x108e1d0,0x108e210}) Call(entry);
    }
    ~Original() {
        for (U entry:{0x10be7d0,0x10be7a0,0x10be770,0x10be4a0}) Call(entry);
        for (auto* name:names) Check(!console32::FindCommand(name));
        console32::FinishCommands();
    }
    void Describe(const char* name) {
        auto* variable=console32::FindCommand(name);
        Check(variable!=nullptr);
        std::printf("%s [%s]\n",variable->name,variable->help);
    }
    void Values() {
        std::printf("%08x %d %08x %08x\n",Word(0x15265a4),int(Word(0x15264c8)),Word(0x15264cc),Word(0x15264d0));
    }
    void Set(const char* text) { console32::ExecuteCommand(text); }
};
} // namespace usersnapvars

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    return usersnapvars::Run<usersnapvars::Original>(argc,argv);
}
