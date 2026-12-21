#pragma once
#include "cmdpickup_fixture.h"
#include <limits>

namespace cmdteleport {
using cmdpickup::U;
using cmdpickup::Bits;
using cmdpickup::Check;
using cmdpickup::Show;
inline U Cell(int x,int z) { return U(x&65535) | U(z)<<16; }
constexpr auto script=R"(
result=''
actor={}
source={}
function source:OnAssignTeleportSpot(passenger,p)
    result=result .. (passenger==actor and 'A' or '?') .. p[1] .. ',' .. p[2] .. ',' .. p[3] .. ';'
end
function source:OnTeleporterReleaseUnit(passenger)
    result=result .. (passenger==actor and 'R' or '?')
end
function actor:OnTeleportUnit(who,p,r)
    result=result .. (who==actor and 'S' or who==source and 'T' or '?')
        .. p[1] .. ',' .. p[2] .. ',' .. p[3]
        .. '/' .. r[1] .. ',' .. r[2] .. ',' .. r[3] .. ',' .. r[4]
end
function actor:OnFailedTeleport() result=result .. 'F' end
)";
struct Trial {
    U id,flags,mode,path,tick,previous;
    bool self,check,nav,group,immobile,motion;
    float time,cooldown,range,bonus,x,z;
    explicit Trial(U i) : id(i),flags(i*0x9e3779b9u),mode(i%15),path(flags&8?1:5),
        tick(140+i%9),previous(i%5?128:0),self((flags&1) || mode>=10),check(flags&2),
        nav(flags&4),group(flags&16),immobile(flags&32),motion(flags&64),
        time(float(int((flags>>8)%8)-2)*.109375f),cooldown(float((flags>>16)%13)*.25f),
        range(i%7==0?5.f:float((flags>>22)%16)),bonus(float((flags>>20)%4)*.5f),
        x(i%7==0?5.f:float((i/3)%10+3)+.25f),z(i%7==0?7.f:float((i/7)%8+3)+.5f) {
        if (mode==5 || mode==6 || mode==7) self=false;
        if (mode==8) path=1;
        if (mode==9) previous=0xfffffffeu;
        if (mode==12) check=false;
        if (mode==13) { check=true;bonus=0;range=5;x=5;z=7; }
        if (mode==14) { check=true;range=std::numeric_limits<float>::quiet_NaN(); }
    }
};
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):1024;
    Driver driver;
    for (U i=0;i<count;++i) {
        Trial d(i);
        Show(i);
        driver.Begin(d);
        for (U step=0;step<20;++step) {
            int state=driver.State();
            if (d.mode==1 && step==0) break;
            if (d.mode==2 && state==2) break;
            if (d.mode==3 && state==3) break;
            if (d.mode==4 && state==4) break;
            if (d.mode==5 && state==3) driver.Kill();
            if (d.mode==6 && state==4) driver.Kill();
            if (d.mode==7 && state==4) driver.DestroySource();
            if (d.mode==11 && step==0) driver.Unknown();
            int delay=driver.Step();
            if (delay<0 || driver.Moved()) break;
            if (state==4) driver.Release();
            if (delay) driver.Advance(delay);
        }
        driver.End();
    }
    return 0;
}
} // namespace cmdteleport
