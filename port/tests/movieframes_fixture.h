#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace movieframes {
using U=std::uint32_t;
inline U trial,created,frame,locks,phase,fail;
inline bool FailLock(unsigned index) { return (trial+frame*7+phase*11+index)%13==3; }
inline int Width() { return 17+trial%13; }
inline int Height() { return 19+trial%17; }
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"movie planes %u line %d\n",trial,line); std::abort(); }
}
inline void Trace(char op,U n) { std::printf("%c%u ",op,n); }
struct Sheet {
    U index,w,h,pitch;
    std::vector<unsigned char> data;
    void Init(U width,U height,U format,U usage,U alternate) {
        index=created++;
        w=width;
        h=height;
        Check(w==U(index>=2?Width()/2:Width()));
        Check(h==U(index>=2?Height()/2:Height()));
        Check(format==5 && usage==(index%2+2) && !alternate);
        pitch=w+((trial+index)%9);
        data.assign(h*pitch,0xc7);
        Trace('C',index);
    }
    bool Ready() const { Trace('G',index); return fail!=index+7; }
    bool Lock(U& stride,void*& pixels) {
        Trace('L',index);
        ++locks;
        if (FailLock(index)) return false;
        pixels=data.data();
        stride=pitch;
        return true;
    }
    void Unlock() { Trace('U',index); }
    void Size() const { Trace('S',index); }
};
inline Sheet planes[6];
inline void Copy(U index,void* target,U bytes,U pitch) {
    auto& state=planes[index*2+1];
    if (FailLock(state.index)) { Trace('F',index); return; }
    Check(bytes==state.pitch*state.h && pitch==state.pitch && target==state.data.data());
    Trace('D',index);
    auto* data=static_cast<unsigned char*>(target);
    for (U n=0;n<bytes;++n) data[n]=static_cast<unsigned char>(trial*7+n*37+index+frame*13);
}
inline void Transfer(U src,U dst) {
    Check(src==dst+1 && !(dst&1));
    U digest=0;
    for (auto b:planes[src].data) digest=digest*317+b;
    Trace('T',src);
    Trace('H',digest);
}

template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<n;++trial) {
        T player;
        frame=phase=locks=created=0;
        fail=trial%19;
        bool ok=player.Create();
        Trace('A',ok);
        player.Query();
        if (ok) for (;frame<3;++frame) { player.Upload(); player.Query(); }
        player.Lost();
        player.Query();
        phase=1;
        created=0;
        fail=(trial*17+3)%23;
        player.Reset();
        player.Query();
        if (player.Visible()) {
            player.Upload();
            player.Query();
        }
        player.Lost();
        player.Query();
        Trace('N',locks);
        std::puts("");
    }
    return 0;
}
} // namespace movieframes
