#pragma once
#include "customaiowners_fixture.h"

namespace customaiheading {
using namespace customaiowners;
inline constexpr char setup[]=R"lua(
function LOC(name)
    return "localized("..name..")"
end
)lua";
struct Case {
    U i;
    bool Parent() const { return i%3!=0; }
    int Left() const { return int(i%880)-220; }
    int Top() const { return int((i*41)%620)-100; }
    int Width() const { return 280+int(i%640); }
    std::string Title() const { return (i%5)?Item(i):"test category "+std::to_string(i); }
};
inline void Trace(int x,int y,const std::string& name,const std::string& label,const std::string& font,
                  int l,int t,int r,int b,int order,bool skip,U color,bool attached) {
    std::printf(" (%d,%d)",x,y);Text(name);Text(label);Text(font);
    std::printf(" %d,%d,%d,%d#%d %u %08x %u",l,t,r,b,order,U(skip),color,U(attached));
}
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    Probe p;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        p.Test(Case{i});
        std::puts("");
    }
    return 0;
}
} // namespace customaiheading