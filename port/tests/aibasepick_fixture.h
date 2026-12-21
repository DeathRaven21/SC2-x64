#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace aibasepick {
using U=std::uint32_t;
constexpr const char* names[]{"South","", "BaseName_123456","Name_01234567890",
    "Starting base with engineer and aircraft factories","SOUTH","BaseName_123456","1"};
constexpr U Count=sizeof(names)/sizeof(names[0]);
constexpr const char* script=R"lua(
brain={} other={}
setmetatable(brain,{__index=moho.aibrain_methods})
function exercise(k)
    local function record(...)
        assert(select('#',...)==1)
        result=(...)
        assert(type(result)=='string')
    end
    local a=({nil,'Upper',true,nil,0,{},'name',false})[k%8+1]
    if k%5==1 then record(brain:StrategicManagerPickStartingBase(nil))
    else record(brain:StrategicManagerPickStartingBase(a,'extra')) end
end
)lua";
template<class T> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):384;
    T t;
    for (U i=0;i<n;++i) {
        t.Prepare(i,1+(i/3)%Count,1+i%Count);
        for (U j=0;j<8;++j) {
            std::printf("%s/",t.Lua(i+j).c_str());
            std::printf("%s/",t.Expansion());
        }
        std::printf("%u\n",t.Index());
    }
    return 0;
}
} // namespace aibasepick
