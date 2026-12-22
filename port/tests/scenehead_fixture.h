#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace scenehead {
using U=unsigned;
inline U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }
inline void Check(bool yes,int line=__builtin_LINE()) {
    if (!yes) { std::fprintf(stderr,"scenehead check %d\n",line);std::abort(); }
}
struct Sample {
    U id,flags,head,count,width,height;
    int levels[6]{};
    float environment[22][6]{},fog[2][9]{},focus[2][7]{};
    U color;
    explicit Sample(U i) : id(i),flags((i+1)*0x76022d8bu),head((i/7)%2),
        count(i%5),width(311+flags%1201),height(99+(flags>>8)%1109),color(i*0x67c5833bu) {
        for (U j=0;j<6;++j) levels[j]=int((flags>>(j*4))&15)-4;
        U n=flags;
        for (auto& row:environment) for (auto& v:row) {
            n=1664525*n+1013904223;
            v=(int(n>>20)-2048)*.03125f;
        }
        for (auto& values:fog) for (auto& v:values) {
            n=1664525*n+1013904223;
            v=(int(n>>17)-16384)*.00311f;
        }
        for (auto& values:focus) for (auto& v:values) {
            n=1664525*n+1013904223;
            v=(int(n>>17)-16384)*.00311f;
        }
    }
    bool Flag(U n) const { return (flags>>n)&1; }
    U Target(U i) const { return (flags>>(i+19))&1; }
    bool Suppress(U i) const { return !World() || (id+i)%4==0; }
    bool Enabled(U n) const { return bool(((id+37)*0x939ea9a7u>>n)&1); }
    U MapWidth() const { return 257+id%37; }
    U MapHeight() const { return 513+id%23; }
    float Distance() const { return float(30+id%75)*1.13f; }
    float Maximum() const { return float(100+id%69)*1.3f; }
    float Eye() const { return Distance()+4.234f; }
    int Tick() const { return int(id)-9; }
    float Fraction() const { return (id%32)*.03125f; }
    float Seconds() const { return (id%64)*.0021f; }
    U Passes() const { return (id/5)%5; }
    float Plane() const { return 7.25f; }
    float Width() const { return 72.5f+(id%13)*3; }
    float Height() const { return 41.75f+(id%19)*5; }
    bool Nothing() const { return id%13==0; }
    bool Oblivion() const { return id%5==2; }
    bool Device() const { return !Nothing() || (id&1); }
    bool UI() const { return Flag(0); }
    bool Session() const { return Flag(1); }
    bool Range() const { return Flag(2); }
    bool World() const { return Flag(3); }
    bool Snap() const { return Flag(4); }
    int Row() const { return id%7; }
    int Col() const { return id%3; }
};
inline const Sample* sample;
inline void Step(char letter,U value=0) { std::printf(" %c%u",letter,value); }
inline void Set(U name,const float* p,U count) {
    Step('s',name);
    for (U i=0;i<count;++i) std::printf(",%x",Bits(p[i]));
}
inline void Levels(int graphics,int shadow,int water) { std::printf(" L%d,%d,%d",graphics,shadow,water); }
inline void State(U head,U w,U h) { std::printf(" H%u,%u,%u",head,w,h); }
template<class T> int Run(int argc,char** argv) {
    const unsigned n=argc>1?std::atoi(argv[1]):512;
    T host;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        Sample test(i);
        sample=&test;
        host.Apply(test);
        std::puts("");
    }
    return 0;
}
} // namespace scenehead
