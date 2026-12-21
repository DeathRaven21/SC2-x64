#pragma once
#include "curvecontrol_fixture.h"
#include <cwchar>

namespace curvepaint {
using namespace curvecontrol;

struct Trial {
    U count,selected;
    int width,height;
    float minimum[2],maximum[2];
    Key keys[12];
    const wchar_t* label;
    Trial(U k,floats::Random& random) {
        count=k%12+1;
        selected=random.Next()%count;
        width=int(random.Next()%750)+1;
        height=int(random.Next()%320)+1;
        minimum[0]=-float(k%9)*.3f;minimum[1]=-float(k%41)*.125f;
        maximum[0]=float(k%37+1)*.625f;maximum[1]=float(k%19+1)*.13f;
        for (U i=0;i<count;++i) {
            float x=minimum[0]+(maximum[0]-minimum[0])*float(i+1)/(count+1);
            if (i && (k+i)%5==0) x=keys[i-1].x;
            keys[i]={x,float(int(random.Next()%201)-100)*.1f,float(random.Next()%35)*.25f};
        }
        label=k%3==0?L"Initial Y Direction":k%3==1?L"Distortion \u03bb":L"";
    }
};
inline void Pen(bool cyan) { Event(cyan?'C':'R'); }
inline void Polygon(int rule) { std::printf(" P%d",rule); }
inline void XY(int x,int y) { std::printf(" %d,%d",x,y); }
inline void Segment(int x,int y,int u,int v) { Event('L');XY(x,y);XY(u,v); }
inline void Rect(int x,int y,int w,int h) { Event('B');XY(x,y);XY(w,h); }
inline void Font(int id) { std::printf(" F%d",id); }
inline void Label(const wchar_t* s,int x,int y) { Text(s);XY(x,y); }
inline Point Measure(const wchar_t* s) {
    Event('M');Text(s);
    int length=int(std::wcslen(s));
    return {length*7+4,11+length%3};
}
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0x743d40};
    Driver::Setup();
    for (U k=0;k<n;++k) {
        std::printf("%u ",k);
        Trial t(k,random);
        Driver d(t);
        d.Paint();
        std::puts("");
    }
    return 0;
}
} // namespace curvepaint
