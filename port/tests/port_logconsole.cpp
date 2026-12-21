#include "../src/moho/LogConsole.h"
#include "gpg/Log.h"
#include "../src/moho/ThreadDispatch.h"
#include <cstdio>
#include <cstdlib>

using namespace Moho;
static Console registry;
static gpg::LogContext* context;
static void StartHistory() { gpg::LOG_StartHistory(); }
static std::string History() { return gpg::LOG_HistoryText(); }                 // 0x4a1ca0
static void Open() { context=new gpg::LogContext("scope"); }
static void Close() { delete context; context=nullptr; }
static void Write(int category,const char* message) { gpg::LOG_Write(category,message); }
static void Execute(const char* command) { registry.Execute(command); }
static std::string Join(const ConsoleArgs& args,const char* sep) {
    return JoinLogArgs(args.begin(),args.end(),sep);
}

static void Debug(LogDiagnostic kind,const ConsoleArgs& args) {
    std::printf("%u",unsigned(kind));
    for (auto& arg:args) std::printf(" [%s]",arg.c_str());
    std::putchar('\n');
}

#include <sstream>
#include <locale>

static void Streams() {
    std::stringbuf buffer("Hello",std::ios::in|std::ios::out);
    char chars[6]{};
    if (buffer.sgetn(chars,3)!=3 || buffer.sputbackc('X')!='X') std::abort();
    std::printf("%s %c ",chars,char(buffer.sbumpc()));
    if (buffer.pubseekoff(0,std::ios::end,std::ios::out)!=5) std::abort();
    std::string bytes(300,'a');
    if (buffer.sputn(bytes.data(),bytes.size())!=300) std::abort();
    if (buffer.pubseekpos(1,std::ios::in)!=1 || buffer.sgetn(chars,5)!=5) std::abort();
    std::printf("%s %s\n",chars,buffer.str().c_str());
    const auto& facet=std::use_facet<std::ctype<char>>(std::locale::classic());
    facet.tolower(chars,chars+5);
    std::printf("%s %c ",chars,facet.tolower('Q'));
    facet.toupper(chars,chars+5);
    std::printf("%s %c\n",chars,facet.toupper('q'));
}

#include "logconsole_script.inc"

int main(int argc,char** argv) {
    struct Capture final : IConOutputHandler {
        std::string text;
        void Output(const char* s) override { text=s; }
    } capture;
    MainThreadDispatcher().RegisterCurrentThread();
    AddConsoleOutputHandler(capture);
    int result;
    {
        LogCommands commands(registry,Debug);
        for (auto name:{"Log","Debug_Warn","Debug_Error","Debug_Assert","Debug_Crash","Debug_Throw"}) {
            auto* cmd=registry.Find(name);
            std::printf("%s %s\n",cmd->Name(),cmd->Help());
            if (!Console::Get().Find(name)) std::abort();
            if (name[0]=='L') continue;
            auto text=std::string(name)+" test \"two words\"";
            Execute(text.c_str());
            Console::Get().Execute(text.c_str());
            if (capture.text!=std::string(name)+" requires a debug handler.") std::abort();
        }
        Streams();
        result=Run(argc>1 ? std::atoi(argv[1]) : 512);
    }
    if (registry.Find("log") || registry.Find("Debug_Warn")) return 3;
    return result;
}
