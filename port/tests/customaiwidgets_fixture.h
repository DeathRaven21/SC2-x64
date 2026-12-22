#pragma once
#include "customaiheading_fixture.h"

namespace customaiwidgets {
using namespace customaiowners;
struct Case : customaiheading::Case {
    float Measure() const { return i%13==0?0.f:float((i*37)%200)*.625f; }
    int Height() const { return i%4==0?24:int((i*73)%67); }
    int Width() const { return i%4==0?480:customaiheading::Case::Width(); }
};
inline void Layer(U type,const std::string& name,int parent,U children,int order,
                  bool visible,bool skip,int left,int top,int right,int bottom) {
    std::printf(" %u#%d/%u@%d=%u%u[%d,%d,%d,%d]",type,parent,children,order,
                U(visible),U(skip),left,top,right,bottom);
    Text(name);
}
inline void Label(const std::string& font,const std::string& text,U color) {
    Text(font);Text(text);Word(color);
}
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    Probe p;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        p.Test(Case{{i}});
        std::puts("");
    }
    return 0;
}
} // namespace customaiwidgets