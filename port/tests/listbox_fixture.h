#pragma once
#include "customaioptions_fixture.h"

namespace listbox {
using namespace customaioptions;
inline float Width(const char* text) { return float(std::strlen(text))*4.375f-.625f; }
struct Case {
    U i;
    int Top() const { return int(i%100)-34; }
    int Bottom() const { return Top()+int((i*51)%201)-9; }
    float Height() const { return 8.f+float(i%40)*.25f; }
    float Leading() const { return float(i%11)*.125f; }
    int Selected() const { return int(i%23)-2; }
    U First() const { return (i*7)%30; }
    bool Measure() const { return i%2; }
    bool HasFont() const { return i%31!=0; }
};
inline void Range(const float* values) {
    for (int j=0;j<4;++j) std::printf(".%g",double(values[j]));
}
inline void State(int selected,unsigned first,int hover) { std::printf(" %d/%u/%d",selected,first,hover); }
inline void Box(int left,int top,int right,int bottom) { std::printf(" %d,%d,%d,%d",left,top,right,bottom); }
inline void Index(U i) { std::printf(":%u",i); }
template<class Probe> int Run(int argc,char** argv) {
    const U trials=argc>1?U(std::atoi(argv[1])):512;
    Probe::Setup();
    floats::Random rng{0xb1ced0};
    for (U i=0;i<trials;++i) {
        Case t{i};
        Probe list(t);
        std::printf("%u",i);
        for (U j=0;j<i%24;++j) {
            U r=rng.Next();
            list.Insert(r%(j+1),r&1,Item(r));
        }
        list.Copy();
        list.Replace(rng.Next()%25,Item(i));
        list.Erase(rng.Next()%24);
        list.Dump();
        list.Bounds();
        for (U j=0;j<7;++j) {
            U r=rng.Next();
            float n=float(int(r%65)-20)*.5f;
            list.Scroll(j,n,r%26);
            list.Trace();
        }
        if (t.HasFont()) list.Fit(t.Measure());
        list.Bounds();
        list.Clear();
        list.Bounds();
        std::puts("");
    }
    return 0;
}
} // namespace listbox