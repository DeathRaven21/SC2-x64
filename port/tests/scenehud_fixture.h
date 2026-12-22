#pragma once
#include <cstdio>
#include <initializer_list>
#include <cstdlib>
#include <cstring>

namespace hud {
using U=unsigned;
inline U trial;
inline U Bits(float f) { U word;std::memcpy(&word,&f,4);return word; }
inline void Check(bool ok) { if (!ok) std::abort(); }
inline bool Flag(U bit) { return bool(trial&(1u<<bit)); }
inline U Head() { return (trial/7)%2; }
inline int Width() { return 11+int((trial*313)%2307); }
inline int Height() { return 7+int((trial*763)%1473); }
inline float Elapsed() { return trial%29?float(trial%357)*.00078125f:0; }
inline float History() { return .5f+float(trial%17)*.125f; }
inline void Frame(U w,U h) { std::printf(" V%u,%u",w,h); }
inline void UI(char c,U head) { std::printf(" %c%u",c,head); }
inline void Text(const char* name,float x,float y,U color) {
    std::printf(" T%s,%x,%x,%x",name,Bits(x),Bits(y),color);
}
inline void Graph(float x,float y,float w,float h,float time) {
    std::printf(" G%x,%x,%x,%x,%x",Bits(x),Bits(y),Bits(w),Bits(h),Bits(time));
}
inline void Network(float x,float y,float dx,float dy) {
    std::printf(" N%x,%x,%x,%x",Bits(x),Bits(y),Bits(dx),Bits(dy));
}
inline void Bandwidth(int x,int y,int w,int h) { std::printf(" B%d,%d,%d,%d",x,y,w,h); }
inline void Matrices(const void* p,const void* v) {
    U values[16];
    for (const void* src:{p,v}) {
        std::memcpy(values,src,sizeof values);
        for (auto n:values) std::printf(" %x",n);
    }
}
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):4096;
    Host h;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        h.Execute();
        std::putchar('\n');
    }
    return 0;
}
} // namespace hud
