#include "framedump_fixture.h"
#include "../src/moho/FrameDumpConsole.h"
#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/ThreadDispatch.h"
#include "gpg/Str.h"

namespace framedump {
using namespace Moho;
struct Native final : IConOutputHandler {
    SimConsoleContext ui;
    Console local;
    draw::FrameDump& state=draw::FrameDump::Get();
    const GameDateTime::Source clock{Now,Sample};
    draw::FrameDumpConsole commands{local,ui,{Profile,[](const std::wstring& path)->std::optional<std::string>{
        if (!Pick(path.c_str())) return std::nullopt;
        return gpg::STR_WideToUtf8(L"S:/test/\u03a9 \u0416");
    },[](lua_State*){ return Default(); },&clock}};
    Native() { AddConsoleOutputHandler(*this); }
    ~Native() { RemoveConsoleOutputHandler(*this); }
    void Output(const char* text) override { Text(text); }
    void Describe(const char* name) {
        auto* entry=Console::Get().Find(name);
        Check(entry && local.Find(name));
        std::printf("%s %s\n",entry->Name(),entry->Help());
    }
    void Begin() {
        state.remaining=0;
        state.directory=Start();
        state.stamp="seed";
    }
    void Execute(const char* line) { local.Execute(line); }
    void Show() { Status(state.outputFrameNumber,floats::Bits(state.rate),state.remaining,state.stamp,state.directory); }
};
} // namespace framedump
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return framedump::Run<framedump::Native>(argc,argv);
}
