#include "perflog.h"
using namespace perf32;

static Node& IntNode(Tree& t,const char* path) { return *Lookup(t.stats,path); }
static void ClearName(Tree& t) { Call(0x41d2b0,{P(&t.stats.mLogName)}); }
static void Begin(Tree& t,const char* name) { Call(0x419520,{0,0,0,0,P(&t.stats)},{P(name)}); }
static void Pulse(Tree&) { Call(0x419db0); }
static void FrameMode(Node& n) { SetMode(n,0x7fffffff); }
static void Record(Tree& t) { Call(0x419560,{0,0,0,0,P(&t.stats)}); }
static void LogTree(Tree& t,U depth) { Call(0x419bc0,{},{P(t.stats.Root()),depth}); }
static float Finish(Tree& t) { return floats::FromBits(CallSSE(0x419580,{},{P(&t.stats)})); }
#include "../perflog_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Prepare();
    return Exercise(argc>1 ? std::atoi(argv[1]) : 1000);
}
