#include "../src/moho/XException.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace stacktest { using namespace Moho; }
#include "callstack_script.inc"
namespace stacktest {
static void Init() { PLAT_InitSymbols(host); }
static void Shutdown() { PLAT_ShutdownSymbols(); }
static unsigned Capture(unsigned n,void** frames) { return PLAT_GetCallStack(n,frames); }
static void Symbol(U a) {
    StackSymbol s;
    if (PLAT_GetSymbol(a,s))
        std::printf("sym%08x,%s,%u,%s,%u,%u ",U(s.address),s.name.c_str(),s.displacement,
                    s.file.c_str(),s.line,s.lineOffset);
    else std::printf("missing ");
}
static std::string Undecorate(const char* p,bool shortName) {
    return PLAT_UndecorateSymbol(host,p,shortName);
}
static std::string Format(int n,void* const* f) { return PLAT_FormatCallstack(n,f); }
static std::string Exception(int n,void* const* f) {
    XException x("test",f,n);
    auto text=std::string(x.what());
    if (text!=x.what()) std::abort();
    XException here("captured");
    return text+" / "+here.what();
}

static void Boundaries() {
    void* frames[32];
    for (auto& frame:frames) frame=reinterpret_cast<void*>(uintptr_t(0xabcdef0042310000ull));
    if (Format(1,frames)!="\tUnknown symbol (address 0xabcdef0042310000)\r\n") std::abort();
    XException x("limit",frames,99);
    if (x.mCallstackCount!=32 ||
        std::string(x.what())!="limit\n\nOriginal callstack:\n\n"+Format(32,frames)) std::abort();
    XException negative("negative",frames,-1),empty("empty",nullptr,4);
    if (negative.mCallstackCount || std::strcmp(negative.what(),"negative")
        || empty.mCallstackCount || std::strcmp(empty.what(),"empty")) std::abort();
    if (!Undecorate(nullptr,true).empty()) std::abort();
}
}
int main(int argc,char** argv) {
    stacktest::Boundaries();
    stacktest::Run(argc>1 ? std::atoi(argv[1]) : 256);
}
