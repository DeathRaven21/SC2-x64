#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <limits>
#include <string>
#include "float_fixture.h"

namespace matchmeta {
using U=std::uint32_t;
inline void Verify(bool ok) { if (!ok) std::abort(); }
inline const char* setup=R"lua(
imports=0
function import(path)
    assert(path=="/lua/common/patchable_metadata.lua")
    imports=imports+1
    return metadata
end
function prepare(i)
    local ranked,unranked,brackets={},{},{}
    metadata={pc_ranked_maps={launch={"Wrong"},season_01={"Wrong"},season_02=ranked},
              pc_unranked_maps={launch=unranked,season_02={"Wrong"}},pc_matching_brackets=brackets}
    if math.mod(i,23)==5 then metadata=nil return end
    if math.mod(i,19)==7 then metadata.pc_matching_brackets=nil end
    local count=math.mod(i*7,31)
    for k=1,count do
        local n=math.mod(k*7+i,31)
        ranked[k]="SC2_MP_"..n
        if math.mod(k,3)==0 then ranked[count+k]="sc2_mp_"..n end
        unranked[k]=string.rep("A",math.mod(n,21)).."map"..n
        local low=n*100
        brackets[k]={name="grade_"..n,min_rating=low,max_rating=low+99+math.mod(i,3)*40}
    end
    if count>0 then
        brackets[count+1]={name="Duplicate",min_rating=brackets[1].min_rating,max_rating=4000}
        brackets[count+2]={name="precise",min_rating=16777216,max_rating=16777220}
        brackets[count+3]={name="unsigned",min_rating=-32768,max_rating=-1}
        brackets[count+4]="ignored"
        brackets[count+5]={name="fraction",min_rating=4100.5,max_rating=4103.25}
        brackets[count+6]={min_rating=5000,max_rating=5100}
    end
end
)lua";
inline std::string Prepare(U i) { return "prepare("+std::to_string(i)+")"; }
inline void Range(U i,U size,U& first,U& last) {
    first=last=0;
    if (!size || i%5==0) return;
    first=(i%5==1 ? 0 : i%size);
    last=(i%5==2 ? size : first+1+(i>>2)%(size-first));
}
inline void Show(U lo,U hi,const char* name) {
    std::printf(" [%u,%u)%s",lo,hi,name?name:"");
}
template<class Client> void Read(Client& client,U i) {
    for (U pool:{0u,1u}) {
        auto n=std::to_string(i%31);
        for (auto& id:{std::string("Wrong"),"sc2_MP_"+n,std::string(i%31%21,'a')+"MAP"+n,
                      std::string("not present"),std::string("SC2_MP_0")})
            std::printf("%d",client.In(pool,id));
    }
    float x=float((i%31)*100);
    for (float rating:{x-1,x,x+98.75f,x+99,x+100,x+101.25f,4100.f,4102.f,4103.f,5003.f,
                       16777216.f,16777220.f,4294967040.f,
                       std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()})
        client.Lookup(rating);
    for (U t=0;t<3;++t) {
        client.Dump(t);
        U first,last;
        Range(i+t*7,client.Size(t),first,last);
        client.Erase(t,first,last);
        client.Dump(t);
    }
    client.Lookup(x);
    std::putchar('\n');
}
} // namespace matchmeta
