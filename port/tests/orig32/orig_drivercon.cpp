#include "console.h"
#include "classic_locale.h"
#include "../drivercon_fixture.h"

namespace drivercon {
using namespace console32;
static void Output(U,const char* value) { std::printf("[%s]",value); }
struct Driver {
    Driver() {
        U values[]{0x1526a1e,0x18ca520,0x1526cbc,0x18ca524};
        for (int i=0;i<4;++i) {
            Call(0x107f960+0x40*i);
            auto* cmd=FindCommand(names[i]);
            if (!cmd || cmd->value!=values[i]) std::abort();
        }
    }
    ~Driver() {
        for (int i=3;i>=0;--i) {
            Call(0x10b1970+0x30*i);
            if (FindCommand(names[i])) std::abort();
        }
    }
    void Describe(int i) {
        auto* cmd=FindCommand(names[i]);
        std::printf(" %s %s",cmd->name,cmd->help);
        Trace();
    }
    void Trace() {
        std::printf(" %d/%d/%.3f/%d",int(*reinterpret_cast<unsigned char*>(0x1526a1e)),
                    *reinterpret_cast<int*>(0x18ca520),double(*reinterpret_cast<float*>(0x1526cbc)),
                    *reinterpret_cast<int*>(0x18ca524));
    }
    void Run(const char* text) { ExecuteCommand(text); }
};
} // namespace drivercon
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    console32::Handler handler(1,drivercon::Output);
    handler.Add();
    int result=drivercon::Cases<drivercon::Driver>(argc>1?std::atoi(argv[1]):64);
    console32::FinishCommands();
    return result;
}
