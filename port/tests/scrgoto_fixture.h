#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>

namespace scrgoto {
using U=std::uint32_t;
static U trial,nextHandle;
static std::wstring value;
static void Check(bool ok) { if (!ok) std::abort(); }
static std::string Narrow(const wchar_t* w) {
    std::string result;
    while (*w) result+=char(*w++);
    return result;
}
static void Widget(char kind,int id,const wchar_t* label,int x,int y,int width,int height,U style,const wchar_t* name) {
    std::printf(" %c:%u,%d,%s,%d,%d,%d,%d,%x,%s",kind,++nextHandle,id,Narrow(label).c_str(),
                x,y,width,height,style,Narrow(name).c_str());
}
static int Read(const std::string& key,int fallback) {
    std::printf(" R%s,%d",key.c_str(),fallback);
    if (trial%3==0) return fallback;
    return key.back()=='x'?int(trial*9%681)-321:int(trial*7%832);
}
static void Write(const std::string& key,int n) { std::printf(" W%s,%d",key.c_str(),n); }
static int moved;
static void Position(int& x,int& y) {
    std::putchar('p');
    x=int(trial)+moved;
    y=int(trial)*-31+moved++;
}
static U Sizer(int orientation) {
    std::printf(" S%u,%d",++nextHandle,orientation);
    return nextHandle;
}
static void Add(char kind,U parent,U child,int proportion,int flags,int border) {
    std::printf(" %c%u,%u,%d,%x,%d",kind,parent,child,proportion,flags,border);
}
static void Default(U h) { std::printf(" D%u",h); }
static void Fit(U h) { std::printf(" F%u",h); }
static void Set(U h,bool old) { std::printf(" Z%u,%d",h,int(old)); }
static void End(int code) { std::printf(" E%d",code); }
static void Close() { std::putchar('x'); }
static int Modal() { return trial%4==0?5101:5100; }
static void Start();
static std::optional<int> Show();
static int Run(unsigned n) {
    Start();
    const wchar_t* samples[]={L"",L"  123 ",L"-41abc",L"+018",L" -03.8",L"0",L"bad",L"12\u03a9",L" \t+0987654abcdefghijklmnop"};
    for (trial=0;trial<n;++trial) {
        nextHandle=0;
        moved=0;
        value=trial%10==9?std::to_wstring(trial*7+1):samples[trial%10];
        auto line=Show();
        Check(nextHandle==8 && moved==2);
        if (line) std::printf(" L%d",*line);
        std::putchar('\n');
    }
    return 0;
}
} // namespace scrgoto
