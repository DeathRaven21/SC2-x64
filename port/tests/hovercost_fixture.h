#pragma once
#include "constructionbar_fixture.h"

namespace worldselect {
inline U BitsOf(float f) { U out; std::memcpy(&out,&f,4); return out; }
struct TipCase {
    Plan plan;
    U builder,target;
    bool bar,skip,enabled;
    int left,top,right,bottom,width,height;
    float rate,duration,mass,energy,costEnergy,costMass,time,supplyEnergy,supplyMass;
    TipCase(U n):plan(Tray(n)) {
        builder=n%17==8 ? 5 : n%11==3 ? 0 : 1;
        target=n&1 ? 2 : 3;
        for (U i=0;i<3;++i) {
            plan.units[i].selected=i==0 || (builder==1 && i<1+((n/2)%3));
            plan.units[i].category=builder;
        }
        bar=n%3;
        enabled=n%23!=19;
        skip=n%4==3 || n%7==5;
        left=200+n%559; top=470+n%119;
        right=left+47+n%13; bottom=top+58;
        width=135+n%33; height=80+n%21;
        rate=n%13==5 ? 0.f : n%19==3 ? 1.e-7f : float(1+n%19)*.25f;
        duration=.25f+float(n%7)*.5f;
        mass=.25f+float(n%19)*.18f;
        energy=.125f+float(n%14)*.125f;
        costEnergy=float((n*3)%201)+0.3f;
        costMass=float((n*5)%161)+0.75f;
        time=float(n%670)*.5f;
        supplyEnergy=float(n*17%330);
        supplyMass=float(n*31%220);
    }
};
constexpr U warning=0xfffc2121u;
inline void PrintTip(int x,int y,int w,int h,const std::string& title,const std::string& role,
                     const std::string& mass,const std::string& energy,const std::string& duration,
                     bool shortMass,bool shortEnergy) {
    std::printf("%d %d %d %d [%s] [%s] [%s] [%s] [%s] %u%u\n",x,y,w,h,title.c_str(),
        role.c_str(),mass.c_str(),energy.c_str(),duration.c_str(),shortMass,shortEnergy);
}
} // namespace worldselect
