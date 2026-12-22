#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char frameScript[]=R"(
local base=import
function import(path)
  if path=='/lua/ui/game/commandmode.lua' then
    return {GetCommandMode=function() emit('G') return '',nil end}
  end
  return base(path)
end
widget={
  OnUpdateCursor=function(self) assert(self==widget) emit('U') end,
  OnIconsVisible=function(self,b)
    assert(self==widget and type(b)=='boolean')
    emit(b and 'Y' or 'N')
  end,
  OnFrame=function(self,seconds)
    assert(self==widget)
    elapsed=seconds
    emit('F')
  end
}
)";
struct FramePlan {
    U n,keys;
    bool keyboard,controller,inside,turning,alternate,blockPan,blockCursor;
    bool primary,secondary,captured,icons,freeCamera,reset,active,refresh;
    bool edge,allowEdge,allowArrows,offset;
    int px,py,w,h,l,t;
    float sx,sy,pan,rotate,panScale,rotateScale;
    explicit FramePlan(U i):n(i),keys((i*15731+10397)&4095),
        keyboard(i%11!=0),controller(i%7==2),inside(i&1),turning(i&4),alternate(i&32),
        blockPan(i%13==6),blockCursor(i%17==0),primary(i&8),secondary(i%6==4),
        captured(i%9==1),icons(i&16),freeCamera(i%3==1),reset(i&64),active(i&128),refresh(i&256),
        edge(i%5!=3),allowEdge(i%8!=5),allowArrows(i%19!=8),offset(i&2),
        px(0),py(0),w(i%17==6?1:1920),h(i%23==2?1:1080),l(offset?-380:0),t(offset?766:0),
        sx(i%4==0?-0.f:i%4==1?0.f:i%4==2?-.375f:.125f),
        sy(i%3==0?0.f:i%3==1?-.875f:1.75f),pan(i&8?5400.f:-21.75f),
        rotate(i&16?10.f:1.8125f),panScale(i%3==0?4.f:3.7f),rotateScale(i&64?2.f:3.125f) {
        int x[]{l,l+w-1,l-1,l+w,l+11};
        int y[]{t,t+h-1,t-1,t+h,t+37};
        px=x[i/7%5];py=y[i/43%5];
    }
    bool Key(int code) const {
        constexpr int list[]{308,32,309,324,127,306,317,319,316,318,315,314};
        std::printf(" k%x",code);
        for (U j=0;j<12;++j) if (list[j]==code) return keys&(1u<<j);
        std::abort();
    }
    float Delta(U step) const {
        float dt[]{0.f,-.125f,.008f,.01666667f,.0333f,1.f,66.66666412353516f,100.f};
        return dt[(n/3+step)%8];
    }
    int Hover(U step) const { return int(n/9+step)%3; }
};
inline void TraceCamera(char code,float x,float y) {
    std::printf(" %c%x,%x",code,Bits(x),Bits(y));
}
inline void TraceFrame(bool active,bool refresh,bool turning,bool visible,bool captured,int dx,int dy,
                       U panX,U panY,U elapsed,const std::string& result) {
    std::printf(" [%d%d%d%d%d/%d,%d/%x,%x/%x/%s]",int(active),int(refresh),int(turning),int(visible),
                int(captured),dx,dy,panX,panY,elapsed,result.c_str());
}
template<class Host> int FrameCases(int argc,char** argv) {
    Host host;
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) {
        FramePlan p(i);
        std::printf("%u",i);
        host.Begin(p);
        for (U step=0;step<3;++step) host.Tick(p,p.Hover(step),p.Delta(step));
        std::puts("");
    }
    return 0;
}
} // namespace mauitest
