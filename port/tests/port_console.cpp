#include "../src/moho/Console.h"
#include "../src/moho/ThreadDispatch.h"
#include "gpg/LuaChunk.h"
#include "float_fixture.h"
#include <memory>
using namespace Moho;
static Console registry;
static lua_State* L;
static std::unique_ptr<ConsoleCommands> builtins;
static std::unique_ptr<CConFunc> funcs[24],capture;
static std::unique_ptr<CConAlias> alias;
static void Capture(const ConsoleArgs& args) {
    std::printf("call");
    for (const auto& arg:args) std::printf("[%s]",arg.c_str());
    std::putchar(' ');
}
struct Handler final : IConOutputHandler {
    void Output(const char* text) override { std::printf("out[%s] ",text); }
};
static void Setup() {
    MainThreadDispatcher().RegisterCurrentThread();
    registry.log=[](const char* text) { std::printf("log[%s] ",text); };
    builtins=std::make_unique<ConsoleCommands>(registry);
    capture=std::make_unique<CConFunc>(registry,"Cap","Capture",Capture);
    alias=std::make_unique<CConAlias>(registry,"copy","Copy args","Cap alias");
    L=luaL_newstate();
    if (!L) std::abort();
    registry.Register(L);
    for (auto& x:Console::bindings) std::printf("%s <global> %s\n",x.name,x.Help());
}
static void Add(unsigned i,const char* name,const char* help) {
    funcs[i]=std::make_unique<CConFunc>(registry,name,help,Capture);
}
static void Remove(unsigned i) { funcs[i].reset(); }
static void Find(const char* name) {
    auto* c=registry.Find(name);
    if (c) std::printf("found[%s/%s] ",c->Name(),c->Help());
    else std::printf("miss ");
}
static void Listing(bool verbose) {
    std::string result="prefix:";
    registry.AppendCommands(result,verbose);
    std::printf("{%s}",result.c_str());
}
static void Complete(const char* prefix) {
    std::putchar('(');
    for (auto& s:registry.Complete(prefix)) std::printf("[%s]",s.c_str());
    std::putchar(')');
}
static void Execute(const char* text,unsigned mode) {
    if (!mode) registry.Execute(text);
    else if (mode==1) registry.ExecuteSave(text);
    else if (mode==4) registry.ExecuteFormat("%s; Cap %d",text,45);
    else {
        lua_getglobal(L,mode==2?"ConExecute":"ConExecuteSave");
        lua_pushstring(L,text);
        if (lua_pcall(L,1,LUA_MULTRET,0) || lua_gettop(L)) std::abort();
    }
}
static void Repeat() { registry.ExecuteLast(); }
static void History() {
    const auto& h=registry.History();
    if (h.empty() || h.size()>100) std::abort();
    std::printf("%u[%s][%s]",unsigned(h.size()),h.front().c_str(),h.back().c_str());
}
static void Finish() {
    CConAlias cycle(registry,"Cycle","Cycle","Cycle");
    registry.Execute("Cycle");
    registry.ExecuteSave("CON_ExecuteLastCommand");
    lua_close(L);
    alias.reset();
    capture.reset();
    builtins.reset();
}
#include "console_script.inc"
int main(int argc,char** argv) {
    Handler handler;
    AddConsoleOutputHandler(handler);
    return Run(argc>1?std::atoi(argv[1]):2000);
}
