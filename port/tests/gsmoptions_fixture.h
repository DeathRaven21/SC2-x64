#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace gsmoptions {
using U=std::uint32_t;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"gsmoptions check %d\n",line);std::abort(); }
}
constexpr const char* inspect=R"lua(
assert(type(probe)=="table" and not probe.changed and probe~=previous)
local r={}
for key,v in pairs(probe) do
    r[#r+1]=key.."="..type(v).."/"..tostring(v)
end
table.sort(r)
result="["..table.concat(r,",").."]"
probe.changed=true
previous=probe
)lua";
template<class Reader> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    Reader reader;
    for (U i=0;i<n;++i) {
        std::string id;
        if (i%6==0) id="SC2_MP_00"+std::to_string(i);
        else if (i%6==1) id="Many Words 100% Complete";
        else if (i%6==2) id="Case/with\\Divider";
        else if (i%6==3) id.assign((i%129)+1,char('a'+i%26));
        else if (i%6==4) id.assign(14+(i%4),'B');
        auto path=reader.Path(id);
        auto values=reader.Options(i%3==1);
        std::printf("%u %s %s\n",i,path.c_str(),values.c_str());
    }
    return 0;
}
} // namespace gsmoptions
