#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace catlua {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::string Id(char catalog,int i) {
    std::string name(1,catalog);
    if (i%3==0) name+="_long_unit_blueprint_id_";
    name+=std::to_string(i);
    if (i%7==2) name.append("\0suffix",7);
    return name;
}
inline std::vector<U> Ordinals(U seed) {
    if (seed%17==0) return {};
    if (seed%7==0) return {0,1,31,32,31,63,64,65,255};
    U count=1+seed%20;
    std::vector<U> items;
    for (U i=0;i<count;++i) {
        seed=1664525*seed+1013904223;
        items.push_back((seed>>8)%512);
    }
    return items;
}
constexpr char script[]=R"lua(
local C=moho.EntityCategory
local ta,tb={_c_object=a},{_c_object=b}
local function show(c)
  local t=EntityCategoryGetUnitList(c)
  return (EntityCategoryEmpty(c) and '!' or '+')..#t..':'..table.concat(t,',')
end
local p,q,r=a+b,a-b,a*b
result=table.concat({
  show(a),show(tb),show(p),show(q),show(r),show(b+a),show(b-a),show(b*a),
  show(C.__add(tb,a)),show(C.__sub(ta,tb)),show(C.__mul(a,tb)),
  show((p*q)+(p*r)),show(a-a),show(a),show(b)
},'|')
a,b=nil,nil
)lua";
template<class Test> int Run(int argc,char** argv) {
    const int count=argc>1 ? std::atoi(argv[1]) : 256;
    Test t;
    for (int i=0;i<count;++i) {
        auto a=Ordinals(i);
        auto b=i%11 ? Ordinals(i*23+1) : a;
        auto result=t.CheckPair(a,b);
        std::printf("%d %s\n",i,result.c_str());
    }
    return 0;
}
} // namespace catlua
