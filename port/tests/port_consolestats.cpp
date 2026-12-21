#include "../src/moho/ConsoleStats.h"
#include "gpg/MemBufferStream.h"
#include "perflog_fixture.h"

using namespace Moho;
using Node=StatItem;

static std::unique_ptr<gpg::Stream> Open(const char* path) {
    struct Capture final : gpg::MemBufferStream {
        Capture() : MemBufferStream(128) {}
        ~Capture() override { perf::output.assign(mWriteStart,mWritePos); }
    };
    perf::filename=path;
    perf::output.clear();
    return std::make_unique<Capture>();
}

struct Session {
    EngineStats stats;
    Console registry;
    ConsoleStats commands{registry,stats,{perf::Now,Open},perf::Print};
};
static void Describe(Session& s,const char* name) {
    auto* command=s.registry.Find(name);
    std::printf("%s [%s]\n",command->Name(),command->Help());
}
static Node& Lookup(Session& s,const char* path) { return *s.stats.GetItem(path); }
static void Execute(Session& s,const char* text) { s.registry.Execute(text); }
static void Record(Session& s) { LogStatFrame(s.stats); }
static void Clear(Session& s,const char* text) { Execute(s,text); }
#include "consolestats_script.inc"

int main(int argc,char** argv) {
    auto& c=Console::Get();
    if (&c!=&Console::Get() || !c.Find("CON_Echo") || !c.Find("con_TestVarStr") ||
        !c.Find("BeginLoggingStats") || !c.Find("ClearStats")) return 3;
    c.log=[](const char*){};
    auto& stats=EngineStats::Get();
    c.Execute("PrintStats; ClearStats; ClearStats Boogers");
    if (!stats.GetItem("Boogers",false)) return 4;
    c.Execute("ClearStats Boogers 1");
    if (stats.GetItem("Boogers",false)) return 5;
    c.Execute("PrintStats");
    auto* leaf=stats.GetItem("Boogers_Squirt",false);
    if (!leaf || StatInteger(*leaf)!=28) return 6;
    c.log=nullptr;
    return Exercise(argc>1?std::atoi(argv[1]):500);
}
