#include "perflog_fixture.h"
#include "../src/moho/PerformanceLog.h"
#include "gpg/MemBufferStream.h"
using namespace Moho;
using U=uint32_t;
using Node=StatItem;
struct Tree { EngineStats stats; };

static Node& IntNode(Tree& t,const char* path) { return *t.stats.GetItem(path); }
static Node& GetFloat(EngineStats& stats,const char* path) { return *GetFloatStat(stats,path); }
static Node& GetString(EngineStats& stats,const char* path) { return *GetStringStat(stats,path); }
static void SetFloat(Node& n,float value) { SetStatValue(n,value); }
static void SetInt(Node& n,int value) { SetStatValue(n,value); }
static void SetText(Node& n,const char* text) { SetStatValue(n,std::string(text)); }
static void ClearName(Tree& t) { t.stats.mLogName.clear(); }
static void Begin(Tree& t,const char* name) { BeginLoggingStats(t.stats,name); }
static void Pulse(Tree& t) { PulseStatFrame(t.stats); }
static void FrameMode(Node& n) { SetStatMode(n,STAT_PULSE_FRAME); }
static void Record(Tree& t) { LogStatFrame(t.stats); }
static void LogTree(Tree& t,U depth) { LogStatTree(*t.stats.Root(),depth,perf::Print); }

static std::unique_ptr<gpg::Stream> Open(const char* path) {
    struct Capture final : gpg::MemBufferStream {
        Capture() : MemBufferStream(128) {}
        ~Capture() override { perf::output.assign(mWriteStart,mWritePos); }
    };
    perf::filename=path;
    perf::output.clear();
    return std::make_unique<Capture>();
}
static float Finish(Tree& t) { return EndLoggingStats(t.stats,{perf::Now,Open}); }
#include "perflog_script.inc"
int main(int argc,char** argv) {
    return Exercise(argc>1 ? std::atoi(argv[1]) : 1000);
}
