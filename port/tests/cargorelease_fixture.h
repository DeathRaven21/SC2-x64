#pragma once
#include "buildoccupancy_fixture.h"

namespace cargorelease {
using placement::U;
using placement::Check;
using placement::Bits;
inline void Show(U n) { std::printf("%x ",n); }
inline constexpr char script[]=R"(
result=''
carrier={OnTransportAttach=function(self,name,other)
 result=result..'B'..name..other.index
end,OnTransportDetach=function(self,name,other)
 result=result..'T'..name..other.index
end}
function passenger(i)
 return {
  index=i,
  OnAddToStorage=function(self,v) result=result..(v==carrier and 'I' or '?')..self.index end,
  OnRemoveFromStorage=function(self,v) result=result..(v==carrier and 'O' or '?')..self.index end,
  CheckCanBeKilled=function(self,v)
   result=result..'K'..v.index
   return i==2
  end,
  CheckCanTakeDamage=function(self,v)
   result=result..'A'..v.index
   return i==1 or i==3
  end,
  OnDamage=function(self,from,amount,v,kind)
   result=result..'D'..self.index..amount..kind..(v and 't' or 'f')..(from==carrier and '+' or '-')
  end,
  DestroyedOnTransport=function(self) result=result..'X'..self.index end,
  OnMotionStateChange=function(self,to,from) result=result..'M'..self.index..to..from end,
  OnLayerChange=function(self,to,from) result=result..'L'..self.index..to..from end
 }
end
a=passenger(0) b=passenger(1) c=passenger(2) d=passenger(3)
)";
constexpr const char* names[]{"a","b","c","d","carrier"};
struct Trial : occupancy::Query {
    U seed,stored,dead,command,destroyed,motion,fly,bones,pending;
    bool dying,air,direct,single,grounded,preserve;
    float rotation[4]{1,0,0,0};
    explicit Trial(U n):Query(n),seed(n*83339+73),stored(n>>1&15),dead(n%7?0:n>>4&15),
        command(n>>5&15),destroyed(n%11?0:n>>3&15),motion(n>>8&15),fly(n>>4&15),
        bones(n>>2&15),pending((n*7^n>>3)&15),dying(n&1),air(n&16),direct(n&64),single(n&128),
        grounded(n&2),preserve(n&4) {
        if (n&8) rotation[0]=rotation[1]=rotation[2]=rotation[3]=.5f;
        if (n&32) { rotation[0]=.8f;rotation[1]=0;rotation[2]=.6f;rotation[3]=0; }
    }
    U Id(U j) const { return 4-j; }
    int Bone(U j) const { return bones>>j&1 ? 0 : j%2?-1:2; }
};
template<class Adapter>
int Run(int argc,char** argv) {
    Adapter a;
    U n=argc>1?std::atoi(argv[1]):4096;
    for (U i=0;i<n;++i) { Show(i);a.Test(Trial(i)); }
    return 0;
}
} // namespace cargorelease
