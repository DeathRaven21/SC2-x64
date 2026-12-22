#pragma once
#include "maui_host.h"

namespace mauitest {
inline std::int64_t now=0;
inline constexpr std::int64_t frequency=1009;
inline constexpr char setup[]=R"(
m=moho.bitmap_methods
c=moho.control_methods
w=moho.wheelbackdrop_methods
function expect(x) emit(x and '1' or '0') end
a={OnInit=function(self) emit('i') end,OnDestroy=function(self) emit('d') end}
expect(w[1]==m)
expect(not pcall(w.GetNumberOfSegments,{}))
expect(not pcall(w.SetInnerThickness,root,.5))
expect(InternalCreateWheelBackdrop(a,root)==a)
expect(c.GetParent(a)==root and c.GetRootFrame(a)==root)
emit(c.GetName(a))
emit('['..w.GetNumberOfSegments(a)..']')
function lazy(t,k)
    local x=t[1]
    local n=0
    t[1]=nil
    setmetatable(t,{__call=function()
        emit(k)
        n=n+1
        return x+n/8
    end})
end
)";
inline constexpr char update[]=R"(
expect(w.SetInnerThickness(a,inside)==a)
emit(c.GetName(a))
expect(w.SetOuterThickness(a,outside)==a)
emit(c.GetName(a))
expect(w.SetNumberOfSegments(a,big)==a)
emit(c.GetName(a))
emit('['..w.GetNumberOfSegments(a)..']')
expect(w.SetNumberOfSegments(a,segments)==a)
expect(w.SetHoldTimeout(a,timeout)==a)
emit(c.GetName(a))
emit('['..w.GetNumberOfSegments(a)..']')
box(a,x,y,width,height,4)
c.SetAlpha(a,opacity)
if texture==1 then m.InternalSetSolidColor(a,'ff80c0e0')
elseif texture>1 then m.SetNewTexture(a,{'x.dds','y.dds'},1) end
if texture==3 then m.SetFrame(a,1) end
if texture==4 then m.SetFramePattern(a,{}) end
if tile then m.SetTiled(a,true) end
if dynamic then
    lazy(a.Top,'T') lazy(a.Left,'L') lazy(a.Right,'R') lazy(a.Bottom,'B')
    lazy(a.Width,'W') lazy(a.Height,'H')
end
)";

inline void Trace(U inner,U outer,U count,U created,U timeout) {
    std::printf(" %08x/%08x/%u/%08x/%08x",inner,outer,count,created,timeout);
}
inline void Bound(U width,U height) { std::printf(" bind(%u,%u)",width,height); }

template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        now=std::int64_t(8193)*i+i%7;
        Driver d;
        std::printf("%u",i);
        d.Run(setup);
        d.Start();
        d.Draw();
        static const char* special[]{"-5.5","2147483648","4294967296","true","nil","'3.25'","1e30"};
        char script[512];
        std::snprintf(script,sizeof(script),
            "inside=%d/8 outside=%d/4 segments=%u+0.625 timeout=%d/8 big=%s "
            "x=%d/4 y=%d/4 width=%d/2 height=%d/4 opacity=%u/8 texture=%u tile=%s dynamic=%s",
            int(i%15)-3,int(i%21)-5,i%23,int(i%17)-3,special[i%7],
            int(i%27)-13,int(i%31)-15,int(i%97)-19,int(i%89)-13,i%9,i%5,
            i%7==1?"true":"false",i%3==2?"true":"false");
        d.Run(script);
        d.Read(i);
        d.Run(update);
        d.Read(i);
        d.Draw();
        now+=(i%11)*128;
        d.Draw();
        if (i%4==2) d.Run("expect(w.SetHoldTimeout(a,'3.25')==a)");
        now+=2048;
        d.Draw();
        d.End();
        d.Run("expect(not pcall(w.GetNumberOfSegments,a))");
        std::printf(" %s\n",d.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
