#include "console.h"
#include "classic_locale.h"
#include "../perforce_fixture.h"
namespace p4 {
using namespace console32;
struct Original {
    Handler handler{0,[](U,const char* s){ Output(s); }};
    Original() {
        SetupCommands();
        handler.Add();
        Call(0x1067810);
        Call(0x1067850);
    }
    ~Original() {
        Call(0x109cd40);
        Call(0x109cd10);
        if (FindCommand("p4_Edit") || FindCommand("p4_IsOpenedForEdit")) std::abort();
        handler.Remove();
        FinishCommands();
    }
    void Show(const char* name) {
        auto* c=FindCommand(name);
        if (!c) std::abort();
        std::printf("%s %s\n",c->name,c->help);
    }
    void Execute(const char* s) { ExecuteCommand(s); }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return p4::Run<p4::Original>(argc>1 ? std::atoi(argv[1]) : 24);
}
