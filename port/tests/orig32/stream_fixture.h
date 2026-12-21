#pragma once
#include "orig32.h"
#include "../streamlog_result.h"
#include <windows.h>
#include <cstring>
#include <cstddef>

struct StringView {
    uint32_t proxy = 0;
    union { char buf[16]; const char* ptr; };
    uint32_t size, res;
    explicit StringView(const std::string& s) : size(s.size()), res(size < 16 ? 15 : size) {
        if (size < 16) memcpy(buf, s.c_str(), size + 1);
        else ptr = s.c_str();
    }
};
static_assert(sizeof(StringView) == 28);
struct Context { uint32_t proxy; StringView *begin, *end, *cap; };
struct Sink { uint32_t* vt; Result* result; bool fail; };
struct IOS { uint32_t* vt; uint32_t unused, state, mask, pad[6]; Sink* sink; };
struct Stream { uint32_t* vb; IOS ios; };
static_assert(offsetof(IOS, sink) == 0x28);
[[maybe_unused]] static void __thiscall Delete(IOS* ios, int owns) { ios->sink->result->deleted += owns; }
static int __thiscall Sync(Sink* sink) { ++sink->result->syncs; return sink->fail ? -1 : 0; }
static Stream* __cdecl Put(Stream* out, int ch) {
    out->ios.sink->result->bytes += static_cast<char>(ch);
    return out;
}
static Stream* __cdecl Insert(Stream* out, const StringView* s) {
    out->ios.sink->result->bytes.append(s->res < 16 ? s->buf : s->ptr, s->size);
    return out;
}
static Stream* __cdecl InsertZ(Stream* out, const char* s) {
    out->ios.sink->result->bytes += s;
    return out;
}

static void InitStreamOperators() {
    HookJump(0xacf1f0, (void*)Put);
    HookJump(0x4e4ca0, (void*)Insert);
    HookJump(0x4e6f30, (void*)InsertZ);
}
