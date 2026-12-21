#pragma once
#include "float_fixture.h"
#include <string>

namespace weaponclass {
using U=std::uint32_t;
#define Check(ok) do { if (!(ok)) {std::fprintf(stderr,"weaponclass %s:%d: %s\n",__FILE__,__LINE__,#ok);std::abort();} } while (false)
inline constexpr char setup[]=R"(
unit={}
function note(x) result=result..x..';' end
local function make(name)
  local cls={}
  cls.__index=cls
  function cls:Probe() note('probe'..name) end
  return setmetatable(cls,{__call=function(proto,owner,...)
      note((owner==unit and 'ctor' or 'bad')..name)
      return setmetatable({},proto)
  end})
end
normal=make('normal')
fallback=make('fallback')
custom=make('custom')
function import(path)
  note('import'..path)
  if path=='/lua/sim/Weapon.lua' then
    if mode==6 then return {} end
    return {Weapon=fallback}
  end
  if mode==4 then return nil end
  return {Class=custom}
end
function begin(n,depth)
  result=''
  mode=n
  unit.Weapons=nil
  local mt={}
  unit.GetWeaponClass=function(self,k)
    note('lookup'..k)
    if mode==5 or mode==6 then return nil end
    if mode==7 then return false end
    return normal,fallback
  end
  if mode==8 then unit.GetWeaponClass=nil end
  weapons={}
  setmetatable(unit,mt)
  if depth==0 then unit.Weapons=weapons end
  if depth==1 then mt.Weapons=weapons end
  if depth==2 then setmetatable(mt,{Weapons=weapons}) end
  if depth==3 then setmetatable(mt,setmetatable({},{Weapons=weapons})) end
end
function finish()
  for k,v in pairs(weapons) do note('set'..k..(v==custom and 'custom' or 'bad')) end
end
)";
struct Sample {
    U mode,depth,slot;
    const char* label;
    const char* path;
    const char* cls;
    explicit Sample(U i) : mode(i%10),depth((i/10)%4),slot((i/8)%7) {
        constexpr const char* names[]{"","X","long-weapon-label-name"};
        label=names[(i/40)%3];
        path=mode==1 || mode==2 || mode==4 ? "/weapons/class.lua":
             mode==3 ? "/absent.lua":mode==9?"/incomplete.lua":"";
        cls=mode==9 ? "":mode==2 ? "Unknown":"Class";
    }
    std::string Start() const { return "begin("+std::to_string(mode)+","+std::to_string(depth)+")"; }
};
inline bool Info(const char* key) {
    std::printf("<%s>",key);
    return !std::strcmp(key,"/weapons/class.lua");
}
inline void Warning(const char* line) { std::printf("(%s)",line); }
template<class T> int Cases(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):480;
    T test;
    for (U i=0;i<n;++i) {
        Sample s(i);
        test.Run(s);
        std::putchar('\n');
    }
    return 0;
}
} // namespace weaponclass