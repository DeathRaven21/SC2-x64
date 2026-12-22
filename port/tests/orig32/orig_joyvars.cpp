#include "console.h"
#include "classic_locale.h"
#include "../joyvars_fixture.h"

namespace joyvars {
struct Original {
    Original() {
        console32::SetupCommands();
        for (auto fn:{0x1086a10,0x1086a50,0x1086a90,0x1086ad0}) Call(fn);
    }
    ~Original() {
        for (auto fn:{0x10b98d0,0x10b98a0,0x10b9870,0x10b9840}) Call(fn);
        if (console32::FindCommand("joy_doubleclickwindow")) std::abort();
        console32::FinishCommands();
    }
    void Describe(const char* key) {
        auto* command=console32::FindCommand(key);
        if (!command) std::abort();
        std::printf("%s %s\n",command->name,command->help);
    }
    void Execute(const char* text) { console32::ExecuteCommand(text); }
    void Report() {
        Values(*reinterpret_cast<unsigned char*>(0x18ca540),*reinterpret_cast<unsigned char*>(0x18ca541),
               *reinterpret_cast<float*>(0x15296f4),*reinterpret_cast<float*>(0x1529708));
    }
};
} // namespace joyvars
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return joyvars::Run<joyvars::Original>(argc,argv);
}
