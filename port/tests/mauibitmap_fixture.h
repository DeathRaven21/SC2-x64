#pragma once
#include "maui_host.h"
#include <vector>

namespace mauitest {
inline constexpr char bitmapScript[]=R"(
picture={
    OnFrame=function(self,delta) emit(delta==0 and '0' or '-') end,
    OnAnimationFinished=function(self) emit('!') end,
    OnAnimationFrame=function(self,n) emit(tostring(n)) end,
    OnAnimationStopped=function(self) emit('s') end}
shared={}
)";
inline U W(U i) { return 12+(i%3)*2; }
inline U H(U i) { return 6+(i%2)*2; }
inline unsigned char Alpha(U i,U x,U y) {
    std::printf(" a%u.%u.%u",i,x,y);
    return ((x+y*7+i*11)%5)?0xff:0;
}
inline void Pattern(const int* first,U count,U capacity) {
    std::printf(" [%u]",capacity);
    for (U i=0;i<count;++i) std::printf("%d",first[i]);
}
inline void Status(int frame,bool playing,bool update,float elapsed) {
    std::printf(" %d.%d%d.%08x",frame,playing,update,Bits(elapsed));
}
inline std::vector<int> Sequence(U n) { return {-5,2,10,0,int(n%7),3,1}; }
inline U MaskWord(U i) { return 0x159263afu*(i+1); }

template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U n=0;n<count;++n) {
        Driver d;
        std::printf("%u",n);
        d.Build(n);
        d.Run("box(picture,-1.5,2.25,45.5,7,3)");
        for (U i=0;i<1+n%6;++i) d.Append(i,(i+n/6)%2);
        d.Share();
        d.Set(n);
        for (float x:{-2.f,-1.5f,0.f,8.125f,31.f,43.99f,44.f})
            std::printf(" %d",d.Hit(x,(n&32)?5.2f:2.25f));
        d.Draw(n);
        for (float dt:{0.f,1.f/12.f,.0001f,.55f,.005f,.2f,.1f}) d.Tick(dt);
        d.End();
        std::printf(" %s\n",d.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
