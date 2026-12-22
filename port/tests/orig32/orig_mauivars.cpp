#include "console.h"
#include "classic_locale.h"
#include "../mauivars_fixture.h"

namespace mauivars {
struct Original {
    Original() {
        console32::SetupCommands();
        for (auto fn:{0x10873a0,0x10873e0}) Call(fn);
    }
    ~Original() {
        for (auto fn:{0x10b9d10,0x10b9ce0}) Call(fn);
        if (console32::FindCommand("ui_AutoAppendMode") || console32::FindCommand("con_disableMouseEvents")) std::abort();
        console32::FinishCommands();
    }
    void Describe(const char* key) {
        auto* command=console32::FindCommand(key);
        if (!command) std::abort();
        std::printf("%s %s\n",command->name,command->help);
    }
    void Execute(const char* text) { console32::ExecuteCommand(text); }
    void Report() {
        Values(*reinterpret_cast<unsigned char*>(0x18ca543),*reinterpret_cast<unsigned char*>(0x18ca544));
    }
};
} // namespace mauivars
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return mauivars::Run<mauivars::Original>(argc,argv);
}
