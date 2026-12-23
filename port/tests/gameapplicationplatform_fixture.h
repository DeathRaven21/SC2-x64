#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
namespace appplatform {
using U=std::uint32_t;
inline U trial;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"platform %u line %d\n",trial,line);std::abort(); }
}
inline void Keys(U action,U bytes,const U* data) {
    Check(bytes==8 || bytes==24);
    std::printf(" %x/%u",action,bytes);
    for (U i=0;i<bytes/4;++i) std::printf("-%08x",data[i]);
}
inline int Metric(int index) {
    Check(index==0x57);
    std::printf(" metric");
    return trial%13?int(trial):0;
}
constexpr wchar_t fake[]=L"fixture target";
inline U Expand(const wchar_t* src,wchar_t* out,U size) {
    Check(!std::wcscmp(src,L"%SystemRoot%\\ehome\\ehshell.exe") && size==260);
    std::printf(" expand");
    std::wcscpy(out,fake);
    return trial%11?(trial%23?U(sizeof(fake)/sizeof(wchar_t)):261u):0;
}
inline U Attributes(const wchar_t* path) {
    Check(!std::wcscmp(path,fake));
    std::printf(" attributes");
    return trial%7?trial%2*16:~U{};
}
inline std::int32_t Open(const wchar_t* verb,const wchar_t* path,int show) {
    Check(!std::wcscmp(verb,L"open") && !std::wcscmp(path,fake) && show==1);
    std::printf(" open");
    constexpr std::int32_t status[]{-1,0,32,33,34,1,2147483647};
    return status[(trial/7)%7];
}

template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    T target;
    const char* options[]{"","/media","/mediacenter","/MEDIACENTER","-mediacenter","/MediaCenter"};
    for (trial=0;trial<count;++trial) {
        U saved[10]{8,trial,8,trial>>1,24,trial>>2,trial*13,trial*31,trial*97,trial*43};
        for (U i:{1u,3u,5u}) saved[i]|=(trial*0x3d52d12cu)&0xfffff000;
        std::printf("%u",trial);
        target.Apply(saved,false);
        std::printf(" restore");
        target.Apply(saved,true);
        const char* args[]{"/mediacenter","/fixture",options[trial%6],"arg"};
        std::printf(" result=%d\n",int(target.Return(trial%19?4:1,args)));
    }
    return 0;
}
} // namespace appplatform
