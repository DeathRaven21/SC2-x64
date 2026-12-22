#include "sound_mixer.h"
#include "UserSoundConsole.h"
#include "ThreadDispatch.h"

namespace usersoundcon {
using namespace Moho;
struct Handler : IConOutputHandler {
    void Output(const char* text) override { std::printf("[%s]",text); }
};
static void Execute(const char* text) { Console::Get().Execute(text); }
static void Status() {
    using C=UserSoundConsole;
    using U=CUserSoundManagerImpl;
    std::printf(" %d:%08x:%d%d:%08x:%08x\n",C::headRelative,floats::Bits(C::headRelativeDepth),
                U::logDiscarded,U::useScreenPos,floats::Bits(C::allowedUpdateTime),floats::Bits(U::listenerYPosMult));
}
} // namespace usersoundcon
#include "usersoundcon_script.inc"

int main(int argc,char** argv) {
    using namespace Moho;
    MainThreadDispatcher().RegisterCurrentThread();
    usersoundcon::Handler handler;
    AddConsoleOutputHandler(handler);
    soundtest::System system;
    soundtest::Init(system);
    Console local;
    {
        UserSoundConsole scope(local);
        for (auto name:usersoundcon::names) {
            auto* cmd=Console::Get().Find(name);
            if (!cmd || !local.Find(name)) return 3;
            std::printf("%s [%s]\n",cmd->Name(),cmd->Help());
        }
        usersoundcon::Run(argc>1?std::atoi(argv[1]):1024);
    }
    for (auto name:usersoundcon::names) if (local.Find(name)) return 4;
    soundtest::Manager().system=nullptr;
}
