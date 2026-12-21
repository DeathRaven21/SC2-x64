// The original StreamLogTarget runs with a capture sink in place of the MSVC 2008
// ostream operators. The exe still does all formatting, splitting, flushing and lifetime handling.
#include "stream_fixture.h"
struct Target { uint32_t* vt; void* node; void* stream; uint8_t owns; };
static void __cdecl Once(void*, void*) {}
static int __cdecl AtExit(void*) { return 0; }

static Result Render(unsigned category, const std::string& text, const std::vector<std::string>& scopes,
                     unsigned prev, unsigned flags, bool failSync) {
    Result result;
    uint32_t vb[] = {0, offsetof(Stream, ios)}, iosVT[] = {P((void*)Delete)}, sinkVT[13]{};
    sinkVT[12] = P((void*)Sync);
    Sink sink{sinkVT, &result, failSync};
    Stream stream{vb, {iosVT, 0, 0, 0, {}, &sink}};
    Target t{};
    Regs r{};
    r.esi = P(&t);
    Call(0xb7fdd0, r, {P(&stream), flags});
    result.attached = t.node != nullptr;
    std::vector<StringView> views;
    views.reserve(scopes.size() + 1);
    for (const auto& s : scopes) views.emplace_back(s);
    auto* end = views.data() + views.size();
    Context ctx{0, views.data(), end, end};
    StringView msg(text);
    r = {};
    r.ecx = P(&t);
    Call(t.vt[1], r, {category, P(&msg), P(&ctx), prev});
    result.bad = (stream.ios.state & 4) != 0;
    Call(t.vt[0], r, {0});
    return result;
}

#include "../streamlog_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    InitStreamOperators();
    HookJump(0xefdfec, (void*)AtExit);
    SetImport(0x10c5594, (void*)GetProcessHeap);
    SetImport(0x10c558c, (void*)HeapAlloc);
    SetImport(0x10c5588, (void*)GetCurrentThreadId);
    Call(0xb7ca30);
    HookJump(0x47b920, (void*)Once);
    return RunScript(argc > 1 ? atoi(argv[1]) : 10000);
}
