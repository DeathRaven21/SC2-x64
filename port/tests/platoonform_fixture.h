#pragma once
#include "skirmres_fixture.h"
#include <string>
#include <vector>

namespace platoonform {
using skirmres::Bits;
using skirmres::U;
using skirmres::Value;
struct Point { float x,y,z; };
constexpr Point center{21.f,0.f,32.f};
constexpr const char* pattern="FormMixedPlatoonOfTestUnits";
struct Trial {
    U i;
    U Count() const { return i ? (i*17)%103:1004; }
    bool Found() const { return i%37!=6; }
    bool Large() const { return i%13==0; }
    U Groups() const { return !i ? 1:i%5; }
    float Radius() const { return Large() ? 100.f:i%17==4 ? -8.f:float(i%20); }
    const char* Category(U j) const {
        constexpr const char* names[]{"A","B","C","D","E"};
        return names[Large() ? 0:(j+i)%5];
    }
    static U Mask(const char* s) {
        constexpr U masks[]{15,3,12,5,0};
        skirmres::Check(s[0]>='A' && s[0]<='E' && !s[1]);
        return masks[s[0]-'A'];
    }
    const char* Squad(U j) const {
        constexpr const char* roles[]{"Unassigned","Attack","Artillery","GUARD","Support","scout"};
        return roles[(i+(j%3)*5)%6];
    }
    const char* Formation(U j) const {
        return (j+i)%3 ? "Line":"A deliberately long formation name";
    }
    int Min(U j) const { return i%7==6 ? -1:int((j*3+i)%5); }
    int Max(U j) const { return i ? int((j+i*7)%18)-1:0; }
    U Id(U j) const { return 3+j*3; }
    U Type(U j) const { return (i+j)%4; }
    U State(U j) const { return Large() ? 0:(j+i)%19; }
    U Base(U j) const { return (i^j)%7; }
    U Source(U j) const { return !Large() && (i+j)%7==5 ? 2:0; }
    Point Position(U j) const {
        return {center.x+float(int((i+j*7)%31)-15),float(j*50),
                center.z+float(int((i*3+j*11)%19)-9)};
    }
};
struct Sample { U id; float distance; };
inline U Offset(Trial t) { return t.i%3==0 ? 0:t.i%3==1 ? t.Count():t.Count()/2; }
inline U Source(Trial t) { return (t.i*13)%t.Count(); }
inline bool UseExisting(Trial t) { return t.Count() && t.i%5<3; }
inline Sample NewValue(Trial t) { return {t.i+0x1000,float(t.i)*.5f}; }
inline std::vector<Sample> SortInput(Trial t) {
    std::vector<Sample> values;
    for (U j=0;j<t.Count();++j) values.push_back({j,float((j*17+t.i*j)%13)});
    return values;
}
inline void Sorted(const std::vector<Sample>& data) {
    for (auto& v:data) Value(v.id);
    std::printf("|");
}
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1 ? std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        Trial t{i};
        Driver f(t);
        Value(f.CanForm());
        f.Form();
        Value(f.CanForm());
        f.Dump();
        f.Sort();
        f.Insert();
        std::putchar('\n');
    }
    return 0;
}
}
