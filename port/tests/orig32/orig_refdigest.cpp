#include "ref_view.h"
#include "../ref_fixture.h"
#include <cstdarg>

namespace reftest {
static int GetCount(const Ref& r) { return int(Call(0x4d0e10,{0,0,0,0,P(&r)})); }
static Ref GetField(const Ref& r,unsigned n) {
    Ref f;
    if (Call(0x4d14a0,{P(&f),n},{P(&r)})!=P(&f)) std::abort();
    return f;
}
static Ref Subscript(const Ref& r,int i) {
    Ref sub;
    if (Call(0x4d0df0,{0,0,0,0,P(&sub),P(&r)},{U(i)})!=P(&sub)) std::abort();
    return sub;
}
static std::string Lexical(const Ref& r) {
    Text text;
    if (Call(0x4d0e40,{P(&r),0,0,0,P(&text)})!=P(&text)) std::abort();
    return {Data(text),text.size};
}
static int __cdecl Trace(std::string* out,const char* format,...) {
    va_list args;
    va_start(args,format);
    size_t old=out->size();
    if (!std::strcmp(format,"%s<NULL>\n")) {
        // This call site passes the MSVC string object by value. Decode
        // its seven words instead of treating a proxy pointer as a C string.
        U words[7];
        for (auto& word:words) word=va_arg(args,U);
        auto p=reinterpret_cast<const char*>(words[6]<16 ? P(words+1) : words[1]);
        out->append(p,words[5]);
        *out+="<NULL>\n";
    } else {
        char text[512];
        int n=std::vsnprintf(text,sizeof text,format,args);
        if (n<0 || size_t(n)>=sizeof text) std::abort();
        out->append(text,n);
    }
    va_end(args);
    return int(out->size()-old);
}
static std::string Digest(const Ref& r,std::string* out,unsigned depth) {
    alignas(8) U context[24]{},digest[4]{};
    Call(0xb7f3f0,{P(context)});
    Call(0x4d0ea0,{},{P(context),P(&r),P(out),depth});
    Call(0xb7fcd0,{0,0,0,0,P(context),P(digest)});
    Text bytes;
    Call(0xb7f320,{},{P(digest),P(&bytes)});
    return {Data(bytes),bytes.size};
}
}
#include "../refdigest_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    HookJump(0xf01e92,reinterpret_cast<void*>(reftest::Trace));
    reftest::Run(argc>1 ? std::atoi(argv[1]) : 512);
}
