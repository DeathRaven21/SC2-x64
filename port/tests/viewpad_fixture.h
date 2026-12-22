#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char padScript[]=R"(
function clear() amount=0 pressure=0 result='' end
function zoom(code,x,b,y,...)
  assert(type(x)=='number' and b==true and type(y)=='number' and select('#',...)==0)
  result=result..code
  amount=x
  pressure=y
end
function import(path)
  assert(path=='/lua/ui/game/zoomslider.lua')
  result=result..'/'
  return {ZoomIn=function(...) zoom('I',...) end,
          ZoomOut=function(...) zoom('O',...) end,
          JoyStickDead=function(b,...)
            assert(type(b)=='boolean' and select('#',...)==0)
            result=result..(b and 'D' or 'M')
          end}
end
clear()
)";
using Short=std::int16_t;
inline Short Axis(U i) {
    constexpr Short v[]{0,1,-1,9999,-9999,10000,-10000,-32768,32767,28144,-8388,991};
    return i%16<12?v[i%16]:Short(i*57267u);
}
struct PadPlan {
    U n;
    bool first,second,third,secondOn,thirdOn;
    bool pending,blocked,focus,disable,snapBack,sticky,invert,armed,trigger;
    float map,lo,hi,set,scale,distance,threshold,elapsed,rate,zoomRate;
    int state;
    Short x,y,tx,ty,zoom,ry;
    explicit PadPlan(U i):n(i),first(i%9==2),second(i%5==1),third(i%11==1),
        secondOn(i&4),thirdOn(i&8),pending(i&2),blocked(i%7==5),focus(i%6==2),
        disable(i%13==4),snapBack(i&16),sticky(i&32),invert(i&64),armed(i&128),trigger(i&256),
        map(i%23==5?0.f:float(1234+(i*37)%305)),lo(i&4?.04f:.025f),hi(i&16?.12f:.2f),
        set(i&32?.08f:.09f),scale(.25f+float(i%17)*.125f),distance(0),threshold(i&512?125.f:230.f),
        elapsed(i%15==0?0.f:float(int(i%110)-10)*.001f),rate(i&8?.015000001f:.0035f),
        zoomRate(i&16?.000015f:-.000017f),state(i%9==7?2:int(i&1)),
        x(Axis(i*13)),y(Axis((i/11)*3)),tx(Axis((i/17)*5)),ty(Axis((i/127)*11)),
        zoom(Axis((i/13)*7)),ry(Axis(i/31)) {
        float values[]{lo*map,Float(Bits(lo*map)-1),set*map,hi*map,Float(Bits(hi*map)-1),
                       threshold,Float(Bits(threshold)-1),threshold+10,-17,Float(0x7fc00123)};
        distance=values[i/3%10];
        if (i%13==0) tx=ty=0;
        if (i%19==1) x=y=0;
    }
    bool Clear() const { return n%23==7; }
    const char* Name() const {
        return n%4==1?"worldcamera":n%4==3?"AuxCamera":"WorldCamera";
    }
    void View(float* origin,float* size) const {
        origin[0]=float(n%97)-70.25f;origin[1]=float(n%11)+.125f;
        size[0]=float(n%201)+1700.75f;size[1]=float(n%123)+931.125f;
    }
};
inline void Output(const char* method,float value) {
    std::printf(" %s%x",method,Bits(value));
}
inline void Output(const char* method,float x,float y) {
    std::printf(" %s%x,%x",method,Bits(x),Bits(y));
}
inline void ShowPad(Short x,Short y,Short tx,Short ty,Short zoom,Short ry,
                    bool pending,bool armed,int held,int state) {
    std::printf(" [%d,%d/%d,%d,%d,%d/%d%d,%d,%d]",x,y,tx,ty,zoom,ry,
                int(pending),int(armed),held,state);
}
template<class Host> int PadCases(int argc,char** argv) {
    Host host;
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<count;++i) {
        PadPlan plan(i);
        std::printf("%u",i);
        host.Begin(plan);
        host.Track(i%3);
        host.Pan(plan.elapsed);
        host.Rotate(plan.elapsed);
        host.Zoom(plan.elapsed);
        host.Show();
        for (U j=0;j<4;++j) {
            auto axis=Axis(i*3+j*11);
            bool snap=host.Snap(axis);
            std::printf(" %d",int(snap));
        }
        host.Timer(i%6);
        host.Show();
        host.Timer((i+1)%4);
        host.Show();
        std::puts("");
    }
    return 0;
}
} // namespace mauitest
