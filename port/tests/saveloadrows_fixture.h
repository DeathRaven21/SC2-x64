#pragma once
#include "saveloadfiles_fixture.h"

namespace saveloadrows {
using namespace saveloadfiles;
enum { N=9, Buttons=0, Keys=N, Values=2*N, List=7*N, Count=List+4 };
inline bool Pad() { return i&4; }
inline bool LoadMode() { return i&8; }
inline int First() { return int((i>>4)%7); }
inline int Selected() { return int((i>>5)%9); }
inline constexpr const char* suggestion="<A new campaign slot>";
inline constexpr U color=0x8721f023;
inline std::string NameAt(int index) {
    const char* single[]{"lb_manager","faction02","color03","value02_right"};
    if (index>=List) return single[index-List];
    const char* pattern[]{"selection0%d","key0%d","value0%d","sel0%d_arrow_l","sel0%d_arrow_r","checkbox0%d","check0%d"};
    char buffer[64];
    std::snprintf(buffer,sizeof buffer,pattern[index/N],1+index%N);
    return buffer;
}
inline void Label(const char* key,const char* text) { std::printf(" %s[%s]",key,text); }
inline void Refresh(const char* name) { std::printf(" *%s",name); }
inline void ListState(int count,int selected,int first,int hover) {
    std::printf(" %d/%d/%d/%d",count,selected,first,hover);
}
inline void RowState(bool visible,int state,int data,U tint) {
    std::printf(" %d%d:%d:%x",visible,state,data,tint);
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    Probe probe;
    for (i=0;i<n;++i) {
        Generate();
        if (i%7==1) rows.clear();
        if (i%9==3) {
            auto& names=rows[Profile()];
            for (int j=0;j<15;++j) names.push_back("test"+std::to_string(j)+"."+Suffix());
        }
        std::printf("%u",i);
        probe.Test();
        std::puts("");
    }
    return 0;
}
} // namespace saveloadrows
