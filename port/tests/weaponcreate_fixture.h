#pragma once
#include "float_fixture.h"
#include <string>

namespace weaponcreate {
using U=std::uint32_t;
using floats::Print;
#define Check(ok) do { if (!(ok)) {std::fprintf(stderr,"weaponcreate %s:%d: %s\n",__FILE__,__LINE__,#ok);std::abort();} } while (false)
inline constexpr char setup[]=R"(
unit={}
result=''
local cls={}
cls.__index=cls
function cls:OnCreate() result=result..(self.owner==unit and 'C' or 'X') end
function cls:OnDestroy() result=result..'D' end
setmetatable(cls,{__call=function(proto,owner)
  result=result..'+'
  return setmetatable({owner=owner},proto)
end})
function unit:GetWeaponClass(key)
  result=result..'k'..key
  return cls
end
)";
struct Sample {
    U index,count,mask,layer;
    bool disabled,manual,validate,found;
    float randomness,radius;
    const char *path,*damage,*name,*deny,*allow;
    explicit Sample(U i)
        : index(i%7),count((i/3)%4),mask((37*i)%128),layer((i&2)?2:1),
          disabled(i&4),manual(i&8),validate(i&16),found(i&32),
          randomness(float(i)*.25f),radius(float(i%113)*.375f),
          path(i&64?"test\\MiXeD-PROJECTILE.bp":""),
          damage(i&1?"Normal":"Long-range ranged damage"),name(i%3?"MainGun":""),
          deny(i&128?"AIR * (BOMBER + GUNSHIP)":""),allow(i&256?"UEF":"") {}
};
inline constexpr const char* names[]{"AIR","LAND","NAVAL"};
template<class T> int Cases(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):512;
    T test;
    test.Empty();
    for (U i=0;i<n;++i) {
        test.Run(Sample(i));
        std::putchar('\n');
    }
    return 0;
}
} // namespace weaponcreate
