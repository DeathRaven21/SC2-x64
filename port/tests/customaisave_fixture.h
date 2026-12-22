#pragma once
#include "customaiload_fixture.h"
namespace customaisave {
using namespace customaiowners;
using customaiload::Values;
struct Trial : customaiload::Case {
    int Slot() const { return i%23==0?-1:i%29==1?257:int((i*7)%10); }
    U Limit() const { return (i/5)%7; }
    U Count() const { return (i/3)%9; }
    U Group(U n) const { return (n+i)%6; }
    bool Inactive(U n) const { return i%7 && (i+n)%3==0; }
    U Local() const { return 100+(i/7)%5; }
    bool Accept() const { return i%5!=1; }
    bool UseSettings() const { return i%2; }
};
inline Trial trial;
inline U draws;
inline U Random(U n) {
    ++draws;
    std::printf(" draw%u",n);
    return n?(trial.i+draws*7)%n:0;
}
inline const char* names[]={"A very long AI player name","Bravo","Zulu"};
inline void Palette() { std::printf(" palette"); }
inline int SessionValue() { std::printf(" value");return int(123-trial.i); }
inline void Mark(U id) { std::printf(" mark%u",id); }
inline void Map(const Values& values) {
    std::printf(" settings%u",U(values.size()));
    for (auto& [key,value]:values) { Text(key);Text(value); }
}
inline void Record(U id,U color1,U color2,U auxiliary,U slot,U faction,bool a,bool b,bool c,U group,
                   const std::string& name,const std::string& difficulty,const Values& values) {
    std::printf(" player%u/%u,%u#%u slot%u faction%u flags%u%u%u group%u",
                id,color1,color2,auxiliary,slot,faction,U(a),U(b),U(c),group);
    Text(name);Text(difficulty);Map(values);
}
inline bool Add() { std::printf(" add%u",U(trial.Accept()));return trial.Accept(); }
inline void Submit(U id) { std::printf(" submit%u",id); }
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    Probe p;
    for (U i=0;i<count;++i) {
        trial.i=i;
        draws=0;
        std::printf("%u",i);
        p.Test(trial);
        p.Dump();
        p.Clear();
        std::puts("");
    }
    return 0;
}
} // namespace customaisave