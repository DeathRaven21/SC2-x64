// port64_memlog.exe: runs tests/memlog_script.inc against the 64-bit port of the log indentation and MemLogScope.
#include "../src/moho/MemLogScope.h"
#include "gpg/Log.h"
#include <cstdint>
#include <cstdlib>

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

int main(int argc, char** argv) {
    static TranscriptTarget target;
    gpg::GetLogBuffer()->AddTarget(&target);
    int r = RunScript(argc > 1 ? atoi(argv[1]) : 2000);
    fflush(stdout); _exit(r);
}