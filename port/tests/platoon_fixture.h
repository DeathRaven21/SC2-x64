#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

namespace platoontest {
using U=std::uint32_t;
constexpr U count=13;
constexpr U groups=10;
constexpr const char* longName="attack_formation_test_long";
constexpr const char* name="Guard";
constexpr const char* prototype="UEB001";
constexpr const char* other="ZZG0123456789abcdef";
inline const char* GroupAI(U i) { return i%3 ? "Air":"LAND"; }
inline const char* GroupTemplate(U i) { return i%2 ? "example template name":"AA"; }
inline const char* GroupName(U i) { return i==0 ? "ArmyPool":i==1 ? name:longName; }
inline const char* Formation(U i) { return i%3==0 ? nullptr:i%3==1 ? longName:"None"; }
inline U Id(U i) { return (i*7+4)%count+0x100003u; }
inline U Flags(U trial,U i) { return trial%7 ? (trial+5*i)%13:0; }
inline std::uint64_t States(U trial,U i) {
    return (std::uint64_t(1)<<((trial*7+i*3)%64)) | (i%4?0:1u<<21);
}
inline U BeaconMode(U trial,U i) { return trial%4?(trial+5*i)%11:6; }
inline U BeaconId(U trial,U i) { return trial%5?i:(i%2); }
inline U Type(U trial,U i) { return (trial+7*i)%3; }
inline U Ordinal(U index) { return index==1 ? 110:32+index; }
inline float Radius(U trial,U i) {
    constexpr float values[]{-4,-1,.25f,25,80,99.5f,10000,15000,0};
    return values[(trial+i*3)%9];
}
inline U Weapons(U trial,U j) { return (trial+7*j)%5; }
inline bool Enabled(U trial,U i) { return (trial+3*i)%7<=4; }
inline float Max(U trial,U i) { return (int((trial+29*i)%107)-26)*.75f; }
struct Point { float x,y,z; };
inline Point Position(U trial,U i) {
    return {(int(trial%37)-11)*1.25f,float(i*3)+.3f,(int(i)-7)*float(trial%11)};
}
inline U Bits(float f) { U b; std::memcpy(&b,&f,4); return b; }
inline void Print(U x) { std::printf("%x,",x); }
inline void Print(Point p) { Print(Bits(p.x)); Print(Bits(p.y)); Print(Bits(p.z)); }

template<class Driver> int Run(int argc,char** argv) {
    Driver::Describe();
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):512;
    for (U trial=0;trial<n;++trial) {
        Print(trial);
        {
            Driver scene(trial);
            scene.Snapshot(1,1);
            U size=trial%14;
            for (U j=0;j<size;++j)
                scene.Assign(1,1,(j*5+trial)%count);
            scene.Snapshot(1,1);
            scene.Filter(int(trial%11)-2);
            scene.Change(trial);
            scene.Snapshot(1,1);
            scene.Snapshot(2,0);
            scene.CheckMembership();
            scene.Transfer();
            scene.Snapshot(0,0);
            scene.CheckMembership();
            for (U k=0;k<5;++k) scene.Assign(1,k+1,(trial+k*3)%count);
            scene.Snapshot(1,1+trial%5);
            if (trial%3==0) {
                scene.Assign(1,6,0);
                scene.Snapshot(1,6);
            }
            scene.Beacons(1,trial);
            scene.Beacons(0,trial);
        }
        Print(U(Driver::Instances()));
        std::puts("");
    }
    return 0;
}
} // namespace platoontest
