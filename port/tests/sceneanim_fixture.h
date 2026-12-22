#pragma once
#include <array>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace sceneanim {
using U=unsigned;
inline void Check(bool value) { if (!value) std::abort(); }
inline float Float(U value) { float x;std::memcpy(&x,&value,4);return x; }
inline U Bits(float value) { U x;std::memcpy(&x,&value,4);return x; }
struct Case {
    U i;
    bool Reverse() const { return i&1; }
    bool Loop() const { return i&2; }
    bool Named() const { return i&4; }
    bool Callback() const { return i&8; }
    U Tracks() const { return i%13==0?0:1+i%2; }
    U Count(U j) const { return (i+3*j)%9; }
    int Frame(U j,U k) const {
        constexpr int times[]={17,0,1,5,8,12,13,20,0,-5,5,INT_MAX};
        return times[(i/7+j*3+k*5)%12];
    }
    int Last() const { return int((i/5)%27); }
    int Rate() const { return int((i*7)%40)-3; }
    int Seek() const { return i%13==4?INT_MIN:i%13==7?INT_MAX:int(i%39)-10; }
    U Values(U j,U k) const { return (i+j+k)%6; }
    U Target(U j,U k,U n) const { return 100+(i+j+k/2+2*n)%8; }
    U Lane(U j,U k,U n,U lane) const {
        U x=(i+3)*0x9e3779b9u+(j*83+17*k+n*13+lane*29)*0x2710001u;
        if (lane<4) return i%11==5?x:x%1024-512;
        return Bits(float(int(x%999)-500)/157.f);
    }
    float Delta(U n) const {
        constexpr float values[]={0,.125f,.25f,1.f,.001f,.5f,2.f,-.5f,.75f,.999f};
        if (n==0 && i%19==3) return Float(0x7fc01001);
        if (n==4 && i%17==3) return 0x1p100f;
        return values[(i/3+n)%10];
    }
    float Blend() const { return float(int(i%109)-37)*.03125f; }
};
inline void Log(U state,U frame,float elapsed) {
    std::printf(" [%u %d %08x]",state,int(frame),Bits(elapsed));
}
inline void Value(U bits) { std::printf(" %08x",bits); }
inline void Callback() { std::printf(" done"); }
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Case t{i};
        Probe p(t);
        p.Lookup(t.Seek());
        p.Interpolate(t.Blend());
        p.Play(t.Reverse());
        p.Dump();
        for (U step=0;step<9;++step) {
            if (step==3) p.Pause();
            if (step==5) p.Play(!t.Reverse());
            if (step==8) p.Stop();
            p.Update(t.Delta(step));
            p.Dump();
        }
        std::puts("");
    }
    return 0;
}
} // namespace sceneanim