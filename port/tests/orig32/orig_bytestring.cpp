#include "orig32.h"
#include "../float_fixture.h"
#include <cstdarg>

struct Text {
    char* ptr = nullptr;
    Text() = default;
    Text(const Text&) = delete;
    Text(Text&& t) : ptr(t.ptr) { t.ptr = nullptr; }
    ~Text() { std::free(ptr); }
    char* Data() const { return ptr; }
    void Assign(const char* s, unsigned n = 0) { Call(0xb92960, {n,0,0,0,0,P(this)}, {P(s)}); }
    char* Resize(unsigned n) {
        Call(0xb929e0, {0,0,0,0,n}, {P(this)});
        return ptr;
    }
    void Append(const char* s, unsigned n = 0) { Call(0xb92b80, {}, {P(this),P(s),n}); }
    void Insert(unsigned p, const char* s, unsigned n = 0) { Call(0xb92c90, {n}, {P(this),p,P(s)}); }
    void Lower() { Call(0xb92fa0, {P(this)}); }
    void Format(const char* f, unsigned i, const char* s) { Call(0xb92ae0, {0,0,0,0,0,P(this)}, {P(f),i,P(s)}); }
    void AppendFormat(const char* f, unsigned i, const char* s) { Call(0xb92b30, {}, {P(this),P(f),i,P(s)}); }
    static Text Formatted(const char* f, unsigned i, const char* s) {
        Text r;
        if (Call(0xb930e0, {0,P(&r)}, {P(f),i,P(s)}) != P(&r)) std::abort();
        return r;
    }
    static Text Concat(const char* a, const char* b) {
        Text r;
        static unsigned calls;
        if (++calls & 1) {
            if (Call(0x7aefa0, {P(&b),0,P(&a),0,P(&r)}) != P(&r)) std::abort();
        } else if (Call(0xb93330, {}, {P(&r),P(a),P(b)}) != P(&r)) std::abort();
        return r;
    }
    static Text FromWide(const wchar_t* s) {
        Text r;
        if (Call(0xb93560, {0,P(s)}, {P(&r)}) != P(&r)) std::abort();
        return r;
    }
    static Text Substring(const char* s, int i, int n) {
        Text r;
        if (Call(0xb935f0, {P(s),unsigned(n)}, {P(&r),unsigned(i)}) != P(&r)) std::abort();
        return r;
    }
    bool operator<(const Text& other) const { return Call(0xb93090, {P(&other),0,P(this)}) & 255; }
    static bool Equal(const char* a, const char* b) { return Call(0xb931e0, {P(a),P(b)}) & 255; }
    static bool StartsWithNoCase(const char* s, const char* prefix) { return Call(0xb93220, {P(s),P(prefix)}) & 255; }
};
static int Encode(wchar_t c, int limit, char* out) {
    return int(Call(0xb93470, {0,unsigned(c),limit < 0 ? 0 : P(out + limit)}, {P(out)}) - P(out));
}
static int __cdecl HostPrint(char* dest, size_t count, const char* fmt, va_list args) {
    return _vsnprintf(dest, count, fmt, args);
}
#include "../bytestring_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    HookJump(0xf21edc, reinterpret_cast<void*>(HostPrint));
    return Run(argc > 1 ? std::atoi(argv[1]) : 12000);
}
