#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char start[]=R"(
m=moho.scrollbar_methods
c=moho.control_methods
a={OnInit=function(self) emit('i') end}
assert(m[1]==c and InternalCreateScrollbar(a,root,axis)==a)
assert(c.GetName(a)=='scrollbar' and c.GetParent(a)==root)
function root:GetScrollValues(axis)
    emit("g"..axis)
    return low,high,top,bot
end
function root:ScrollLines(axis,n) emit('l'..axis..n) end
function root:ScrollPages(axis,n) emit('p'..axis..n) end
function root:ScrollSetTop(axis,n) emit('t'..axis..n) end
function trace()
    local a1,a2=m.GetVisibleLines(a)
    emit('['..a1..','..a2..']')
    assert(m.DoScrollLines(a,2.5)==a and m.DoScrollPages(a,-.25)==a)
end
trace()
assert(m.SetNewTextures(a,'bg.dds',nil,'top.dds',nil)==a)
)";
inline void Vertex(float x,float y,float z,U color,float u,float v) {
    std::printf(" %08x/%08x/%08x/%08x/%08x/%08x",Bits(x),Bits(y),Bits(z),color,Bits(u),Bits(v));
}
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U n=0;n<count;++n) {
        Driver d;
        std::printf("%u",n);
        d.Run(n&1?"axis='Horz'":"axis='Vert'");
        d.Run(start);
        float x=float(n%37)-18.25f,y=float(n%19)-9.5f;
        float w=float((n*11)%139)+2,h=float((n*17)%163)+1;
        if (n&2) w=-w;
        if (n&4) h=-h;
        char script[256]{};
        std::snprintf(script,sizeof(script),
            "box(a,%f,%f,%f,%f,0) low=%d high=%d top=%d bot=%d",
            double(x),double(y),double(w),double(h),int(n%7)-2,int(n%11)*8,
            int((n*17)%19)-1,int((n*7)%41)+7);
        d.Run(script);
        d.Draw(n);
        d.Event(5,1,x,y,0);
        d.Event(8,0,x,y,-1);
        d.Run("assert(m.SetScrollable(a,root)==a) trace()");
        d.Draw(n);
        d.Run("assert(m.SetNewTextures(a,nil,'middle.dds',nil,'bottom.dds')==a)");
        d.Draw(n);
        d.Event(1,0,x,y,0);
        d.Event(5,2,x,y,0);
        d.Event(8,0,x,y,int(n%3)-1);
        d.Event(6,1,x+w*.5f,y+h*.5f,0);
        d.Event(5,1,x+w,y+h,0);
        d.Run("low=-5 high=95 top=20 bot=70 box(a,120.25,10.5,-100,80,0)");
        d.Draw(n);
        d.Event(5,1,27,11,0);
        d.Event(6,1,61,36,0);
        d.Event(5,1,110,79,0);
        d.Event(5,1,20.25f,10.5f,0);
        d.Run("assert(m.SetNewTextures(a,nil,'missing.dds','missing.dds',nil)==a)");
        d.Draw(n);
        if (n%13==0) {
            d.Run("top=0/0 bot=1/0");
            d.Draw(n);
            d.Run("low=0 high=0 top=3 bot=7");
            d.Draw(n);
        }
        d.Direct(n);
        d.Run("trace()");
        std::printf(" %s\n",d.Result().c_str());
        d.TearDown();
    }
    return 0;
}
} // namespace mauitest
