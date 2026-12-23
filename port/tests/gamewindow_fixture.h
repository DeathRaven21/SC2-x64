#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>

namespace gamewindow {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Case {
    U seed;
    bool Iconic() const { return seed&1; }
    bool Loading() const { return seed&2; }
    bool Blocked() const { return seed&4; }
    bool Movie() const { return seed&8; }
    bool Configuring() const { return seed&16; }
    bool Maximize() const { return seed&32; }
    bool Accept() const { return seed&64; }
    int X() const { return int(seed%2600)-1400; }
    int Y() const { return int(seed%1230)-540; }
    int Width() const { return 300+int(seed%2049); }
    int Height() const { return 189+int(seed%1137); }
    const char* Title() const {
        const char* labels[]{"","SC2","Unit \xc3\xa9","Long display caption \xe4\xba\x8c"};
        return labels[(seed>>7)&3];
    }
};
inline Case current;
inline unsigned queries;
inline void Create(const wchar_t* title,int x,int y,int w,int h,U style,const wchar_t* name) {
    Check(!std::wcscmp(name,L"frame"));
    std::printf(" C%d,%d,%d,%d,%x/",x,y,w,h,style);
    while (*title) std::printf("%04x",unsigned(*title++));
}
inline void Limit(int w,int h) { std::printf(" L%d,%d",w,h); }
inline void Icon(const wchar_t* name,int kind) {
    Check(!std::wcscmp(name,L"IDI_WIN_FAICON"));
    std::printf(" I%d",kind);
}
inline void Maximize(bool value) { std::printf(" M%d",value); }
inline bool Minimized() { std::putchar('m');return current.Iconic(); }
inline void Position(int& x,int& y) {
    x=current.X()+int(queries);
    y=current.Y()-int(queries);
    ++queries;
    std::putchar('p');
}
inline std::string Lookup(const char* table,const char* key) {
    auto name=std::string(table?table:"global")+"/"+key;
    std::printf(" %s",name.c_str());
    return name;
}
inline void Prompt(const char* msg,const char* yes,const char* no) {
    std::printf(" [%s,%s,%s]",msg,yes,no);
}
inline void Exit() { std::printf(" exit"); }
inline void Destroy() { std::printf(" destroy"); }
inline void Output(int x,int y,bool busy,bool max) { std::printf(" %d,%d,%d,%d",x,y,busy,max); }

template<class Player>
int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):128;
    Player player;
    for (int i=0;i<count;++i) {
        current={U(i)*2654435761u};
        queries=0;
        std::printf("%d",i);
        player.Step(current);
        std::putchar('\n');
    }
    return 0;
}
} // namespace gamewindow
