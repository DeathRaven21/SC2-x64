#pragma once
#include "float_fixture.h"

namespace attackertest {
using U=std::uint32_t;
using floats::Print;
#define Check(ok) do { if (!(ok)) { std::fprintf(stderr,"attacker %s:%d: %s\n",__FILE__,__LINE__,#ok); std::abort(); } } while (false)
inline constexpr unsigned count=3;
inline constexpr const char* labels[]{"Laser","Long ranged launcher","Laser"};
inline constexpr const char* tables[]{"weapon","spare","backup"};
inline constexpr const char* setup=R"(
result=''
victim={}
attacker={}
owner={OnAttackerSetDesiredTarget=function(self,t)
  if self==owner then result=result..(t==victim and '+' or t==nil and '-' or '!') end
end}
local function make(id)
  local t={}
  for k,v in pairs{OnLostTarget='L',OnGotTarget='G',OnHaltFire='H',OnDestroy='D'} do
    t[k]=function(self) if self==t then result=result..v..id end end
  end
  return t
end
weapon=make('1')
spare=make('2')
backup=make('3')
)";
struct Sample {
    U index,type,primary,mode,event,flags;
    float seconds;
    bool Bit(int b) const { return flags&(1u<<b); }
    Sample(U i,U a) : index(i),type(i%4),primary((i/2)%4),mode((i/4)%4),event((a>>14)%9),flags(a) {
        constexpr float intervals[]{.01f,0.f,-2.f,.2f,.5f,.61f,3.f,100.f};
        seconds=intervals[a%8];
    }
};
inline void Event(U id,U event) { Print(100*id+event); }

template<class T> int Cases(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):1024;
    floats::Random rng{0x693c60};
    {
        T test;
        test.Validate();
        for (unsigned i=0;i<n;++i) {
            Sample s(i,rng.Next());
            test.Run(s);
            test.Events();
            std::putchar('\n');
        }
        test.Digest();
    }
    T::Finish();
    return 0;
}
} // namespace attackertest
