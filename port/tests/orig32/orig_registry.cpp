#include "orig32.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
static int __cdecl FormatCRT(char* p, size_t n, size_t limit, const char* f, va_list args) {
    return _vsnprintf_s(p,n,limit,f,args);
}
static void Reset() { Call(0xb7c860); }
static void Add(void* item, const char* name) { Call(0xb7c8d0,{0,0,0,0,0,P(name)},{P(item)}); }
static void Remove(void* item) { Call(0xb7c930,{0,P(item)}); }
static void RunVisit(float v) {
    uint32_t bits;
    memcpy(&bits,&v,4);
    Call(0xb7c810,{}, {bits});
}
static void* At(unsigned i) { return reinterpret_cast<void**>(0x18c9900)[i]; }
static const char* Name(unsigned i) { return reinterpret_cast<const char*>(0x18c9950 + i * 128); }
static int Format(char* dst, unsigned n, const char* text, unsigned value) {
    return Call(0xb7c840,{0,0,P(dst),0,n},{P("%s-%u"),P(text),value});
}
#include "../registry_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xf0e45a,(void*)FormatCRT);
    HookJump(0xed8660,(void*)Visit);
    return Run(argc > 1 ? atoi(argv[1]) : 2000);
}
