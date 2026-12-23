#include "hudtipvars_fixture.h"
#include "../src/moho/HudTooltipSettings.h"
#include "../src/moho/Console.h"
#include "../src/moho/ThreadDispatch.h"

namespace hudtipvars {
using Moho::ui::HudTooltipSettings;
struct Native {
    Moho::Console& commands=Moho::Console::Get();
    void Describe(const char* key) {
        auto* cmd=commands.Find(key);
        if (!cmd) std::abort();
        std::printf("%s %s\n",cmd->Name(),cmd->Help());
    }
    void Execute(const char* line) { commands.Execute(line); }
    static U Bits(float f) {
        U u;
        std::memcpy(&u,&f,sizeof u);
        return u;
    }
    void Dump() {
        std::printf("%08x %08x %08x\n",Bits(HudTooltipSettings::hoverTime),
                    Bits(HudTooltipSettings::renderOffset),Bits(HudTooltipSettings::screenCheck));
    }
};
} // namespace hudtipvars
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return hudtipvars::Run<hudtipvars::Native>(argc,argv);
}
