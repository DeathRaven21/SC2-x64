#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cwchar>
#include <string>
#include <vector>

namespace appwin {
using U=std::uint32_t;
static void Check(bool ok) { if (!ok) std::abort(); }
static unsigned trial;
static constexpr U owner=0x184,block=0x905;
static std::vector<wchar_t> memory;
static bool open,locked,owned,failWriteLock;
static std::wstring source;
static void Print(const wchar_t* s) {
    while (*s) std::printf("%04x",unsigned(*s++));
    std::putchar(',');
}
static U Window() { std::putchar('W');return owner; }
static int Message(U h,const wchar_t* text,const wchar_t* title,U flags) {
    std::printf(" M%u,%x,",h,flags);
    Print(title);Print(text);
    return int(trial%10);
}
static U Allocate(U flags,U bytes) {
    if (!failWriteLock) std::printf(" A%x,%u",flags,bytes);
    Check(!owned && bytes%2==0);
    if (trial%8==1) return 0;
    owned=true;
    memory.assign(bytes/2,L'O');
    return block;
}
static U Release(U h) {
    Check(h==block && !locked && !open && owned);
    owned=false;
    if (!failWriteLock) std::putchar('F');
    return 0;
}
static wchar_t* Lock(U h) {
    Check(h==block && !locked);
    if (!failWriteLock) std::putchar('L');
    if ((!owned && trial%8==2) || failWriteLock) return nullptr;
    locked=true;
    return owned?memory.data():source.data();
}
static U Unlock(U h) {
    Check(h==block && locked);
    locked=false;
    std::putchar('U');
    return 1;
}
static U Available(U format) {
    Check(format==13);
    std::putchar('V');
    return trial%8!=3;
}
static U Open(U h) {
    Check(!open && !locked);
    std::printf(" O%u",h);
    return open=trial%8!=4;
}
static U Close() { Check(open && !locked);open=false;std::putchar('C');return 1; }
static U Get(U format) { Check(open && format==13);std::putchar('G');return trial%8==5?0:block; }
static U Clear() { Check(open && owned);std::putchar('E');return trial%8!=6; }
static U Publish(U format,U h) {
    Check(open && owned && format==13 && h==block && !memory.empty() && !memory.back());
    std::putchar('P');
    Print(memory.data());
    if (trial%8==7) return 0;
    owned=false;
    return block;
}
static void Start();
static void Bind(bool);
static std::string Read();
static bool Write(const wchar_t*);
static bool Show(const char*,const char*,bool);
inline int Run(unsigned count) {
    Start();
    for (trial=0;trial<count;++trial) {
        Bind((trial/8)%2);
        source=trial%11?std::wstring(trial%71,L'x')+L"\u00e9\u263a\n\u03c9":L"";
        auto text=Read();
        std::printf(" <%s>",text.c_str());
        Check(!open && !locked && !owned);
        bool ok=Write(source.c_str());
        Check(!open && !locked && !owned);
        std::printf(" %d",int(ok));
        for (bool confirm:{false,true}) {
            auto answer=Show("Header \xc3\xa9",text.c_str(),confirm);
            std::printf(" %d",int(answer));
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace appwin
