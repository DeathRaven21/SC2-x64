#include "mauivars_fixture.h"
#include "../src/moho/MauiInputSettings.h"
#include "../src/moho/Console.h"
#include "../src/moho/ThreadDispatch.h"

namespace mauivars {
struct Native {
    Moho::Console& commands=Moho::Console::Get();
    void Describe(const char* key) {
        auto* command=commands.Find(key);
        if (!command) std::abort();
        std::printf("%s %s\n",command->Name(),command->Help());
    }
    void Execute(const char* text) { commands.Execute(text); }
    void Report() {
        Values(Moho::MauiInputSettings::disableMouseEvents,Moho::MauiInputSettings::autoAppendMode);
    }
};
} // namespace mauivars
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return mauivars::Run<mauivars::Native>(argc,argv);
}
