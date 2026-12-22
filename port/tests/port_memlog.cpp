// port64_memlog.exe: runs tests/memlog_script.inc against the 64-bit port of the log indentation and MemLogScope.
#include "../src/moho/MemLogScope.h"
#include "gpg/Log.h"
#include <cstdint>
#include <cstdlib>
#include <condition_variable>
#include <mutex>
#include <thread>

typedef Moho::MemLogScope Scope;
static void M_init() { Moho::LogIndentInit(); }
static void M_push() { Moho::LogIndentPush(); }
static void M_pop() { Moho::LogIndentPop(); }
static Scope* M_new(const char* format) { std::string f(format); return new Moho::MemLogScope(f); }
static void M_setStat(Scope* s, int v) { s->mStats[7] = v; }
static void M_delete(Scope* s) { delete s; }
static int M_depth() { return Moho::gLogIndentDepth; }
static int M_width() { return Moho::gLogIndentWidth; }
static void M_indent(unsigned* len, unsigned* hash) {
    uint32_t h = 2166136261u;
    for (char c : Moho::gLogIndent) h = (h ^ static_cast<unsigned char>(c)) * 16777619u;
    *len = static_cast<unsigned>(Moho::gLogIndent.size()); *hash = h;
}

#include "memlog_script.inc"

// A log target that prints every line into the transcript (the original side hooks the log's write function).
struct TranscriptTarget : gpg::LogTarget {
    void OnMessage(int category, const std::string& text, const std::vector<std::string>&, int) override { LogLine(category, text.c_str()); }
};

// Native workers share one indentation string. Check it at two quiescent
// points, while all workers hold nested scopes and after they leave.
static void CheckParallelIndent() {
    constexpr int workers=8, levels=8;
    std::mutex mutex;
    std::condition_variable changed;
    int ready=0,entered=0;
    bool begin=false,leave=false;
    M_init();
    std::thread threads[workers];
    for (auto& worker:threads) worker=std::thread([&] {
        {
            std::unique_lock lock(mutex);
            ++ready;
            changed.notify_all();
            changed.wait(lock,[&] { return begin; });
        }
        for (int j=0;j<levels;++j) M_push();
        {
            std::unique_lock lock(mutex);
            ++entered;
            changed.notify_all();
            changed.wait(lock,[&] { return leave; });
        }
        for (int j=0;j<levels;++j) M_pop();
    });
    {
        std::unique_lock lock(mutex);
        changed.wait(lock,[&] { return ready==workers; });
        begin=true;
        changed.notify_all();
        changed.wait(lock,[&] { return entered==workers; });
        if (M_depth()!=workers*levels ||
            Moho::gLogIndent!=std::string(workers*levels*M_width(),' ')) std::abort();
        leave=true;
        changed.notify_all();
    }
    for (auto& worker:threads) worker.join();
    if (M_depth() || !Moho::gLogIndent.empty()) std::abort();
}

int main(int argc, char** argv) {
    CheckParallelIndent();
    static TranscriptTarget target;
    gpg::GetLogBuffer()->AddTarget(&target);
    int r = RunScript(argc > 1 ? atoi(argv[1]) : 2000);
    fflush(stdout); _exit(r);
}