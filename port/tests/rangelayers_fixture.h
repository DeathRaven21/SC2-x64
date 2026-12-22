#pragma once
#include "rangeextract_fixture.h"
#include <vector>

namespace worldselect {
struct Layers {
    U i;
    U focus=i%11?i%2:~0u;
    U head=(i/3)&1;
    bool valid=i%17!=5;
    bool selected=i%5!=3,highlighted=i%4!=1,build=i%6!=3,area=(i%7)<3;
    float fraction=float(i%17)*.0625f;
    float radius=float(i%32)*.5f,feather=float(i%13)*.25f;
    float color[4]={.1f,.25f,.75f,fraction};
    float position[3]={float(i%63),4.5f,18.25f};
    float zoom=i%9==7?Real(0x7fc00001):float(i%5)+124;
    U width=128+i%1920,height=128+i%1080;
    U Width(U h) const { Verify(h==head); return i%47?1931+h+i:0xf0000000u+i; }
    U Height(U h) const { Verify(h==head); return i%31?1080+h+i:0x1031241u+i; }
    U Target() const { return (i/5)%3; }
    bool Chosen(U n) const { return (i+n*3)%4!=1; }
    bool Built(U n) const { return (i+2*n)%5==2; }
    bool Dead(U n) const { return (i+3*n)%7==3; }
    U Sensor(U n,U slot) const { return ((i*67+n*23+slot*71)%13)*3; }
    std::string Script() const {
        return "function import(path) return {GetCommandMode=function() return "+
            std::string(i%3==0?"'build'":i%3==1?"'buildanchored'":"''")+
            ",{name='lifter'} end} end";
    }
    template<class Define>
    std::vector<std::string> Setup(Define define) const {
        const char* names[]={"AllIntel","Radar","Omni","Sonar","Shields","Unknown",
                             "AllMilitary","Maximum","WaypointAbility"};
        std::vector<std::string> active;
        for (U j=0;j<9;++j) {
            U u=i*47+j*37;
            U mask=u%6>=4?3:u%4;
            define(names[j],mask,0xff010002+u,0x20304050+u,0x40ff0110+u,bool(u&1));
            if (i%13 && u%4) active.emplace_back(names[j]);
        }
        if (i%13==1) active.insert(active.begin(),"Radar");
        return active;
    }
};
inline void LayerWords(const void* data,U count) {
    for (U j=0;j<count;++j) {
        U word;
        std::memcpy(&word,static_cast<const unsigned char*>(data)+j*4,4);
        Show(word);
    }
}
template<class Driver,class Rules> void RunLayers(Rules rules,U count) {
    Data grids;
    for (U i=0;i<count;++i) {
        Show(i);
        Driver driver(grids,rules);
        driver.RenderLayers(Layers{i});
        std::putchar('\n');
    }
}
} // namespace worldselect
