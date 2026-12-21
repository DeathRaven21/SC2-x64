#pragma once
#include "curvecontrol_fixture.h"

namespace curvepanel {
using namespace curvecontrol;
struct Trial {
    int id;
    float range,lo,hi,value,spread;
    U count;
    Key keys[5];
    explicit Trial(U i) : id(0x25d+int(i%27)),range(2.125f+float(i%13)*.5f),
        lo(-float(i%10)*.125f),hi(float(i%11+1)*1.375f),value(float(i%12)*.03125f),
        spread(float(i%37)*.0078125f),count(i%5+1) {
        for (U j=0;j<count;++j)
            keys[j]={float(j+1)*range/(count+1),float(int(j)-3)*.03125f,float(j)*.75f};
    }
};
inline void Widget(U h,U parent,int id,const wchar_t* name,const wchar_t* text=nullptr,int style=0) {
    std::printf(" W%u,%u,%d,%x",h,parent,id,U(style));Text(name);
    if (text) Text(text);
}
inline void Sizer(U h,int orientation) { std::printf(" Z%u,%d",h,orientation); }
inline void Add(char method,U h,U child,int p,int flags,int border) {
    std::printf(" %c%u,%u,%d,%x,%d",method,h,child,p,U(flags),border);
}
inline void Set(U h,const wchar_t* text) { std::printf(" T%u",h);Text(text); }
inline void Mark(U selected,U count,float low,float high) {
    std::printf(" %u/%u ",selected,count);Show(low);Show(high);
}
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    Driver::Setup();
    for (U k=0;k<n;++k) {
        std::printf("%u",k);
        Trial t(k);
        {
            Driver d(t);
            d.Update();
            d.Record();
            const wchar_t* samples[]{L"-9.25",L"1.53125",L"3.125text",L"0.001",L" 2.25",L"bad",L"0.0009",L"9.8e-3"};
            for (int i=0;i<5;++i) {
                d.Edit(0x26e + i,samples[(k+3*i)%8]);
                d.Record();
            }
            d.Update();
            d.SetCurve(t);
            d.Record();
            d.Edit(0x26f,L"4");
            d.First();
            d.Edit(0x271,L"0");
            d.Edit(0x272,k&1?L"0.001":L"0.0010001");
            d.Record();
            d.Update();
        }
        std::puts("");
    }
    return 0;
}
} // namespace curvepanel
