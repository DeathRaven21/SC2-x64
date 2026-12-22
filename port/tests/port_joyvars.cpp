#include "joyvars_fixture.h"
#include "../src/moho/Joystick.h"
#include "../src/moho/Console.h"
#include "../src/moho/ThreadDispatch.h"

namespace joyvars {
struct Native {
    Moho::Console& commands=Moho::Console::Get();
    void Describe(const char* key) {
        auto* command=commands.Find(key);
        if (!command) std::abort();
        std::printf("%s %s\n",command->Name(),command->Help());
    }
    void Execute(const char* text) { commands.Execute(text); }
    void Report() {
        auto& stick=Moho::Joystick::Get();
        Values(stick.useJoystickInput,stick.idleSuppressed,stick.doubleClickMs,stick.holdMs);
    }
};
} // namespace joyvars
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return joyvars::Run<joyvars::Native>(argc,argv);
}
