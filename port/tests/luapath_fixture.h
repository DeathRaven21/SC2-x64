#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace luapath {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"luapath check %d\n",line);std::abort(); }
}
constexpr const char* data=R"lua(
local child={key="ok",blank=false,[""]="suffix",[2]="slot"}
root=setmetatable({
    Configurations={standard={teams={{name="FFA"},other=3}}},
    [0]="zero",[1]=child,[2]="two",[-1]="minus",[10]="ten",
    [2147483648]="high",[-2147483648]="lowest",[256]="byte",
    ["01"]="string-one",["1"]="another",["-"]="dash",["a"]=child,
    [""]="empty",["x2"]="text",["1e"]="unfinished",
    ["0x10"]="hex",["nan"]="nanText",["inf"]="infText",["spaces "]="trailing",
    ["R"]={[""]=child},[16]="sixteen",["a.b"]="literal"
},{__index=function() return "unexpected" end})
)lua";
constexpr const char* inspect=R"lua(
if type(probe)=="table" then result="table"
else result=type(probe).."="..tostring(probe) end
)lua";
template<class Reader> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Reader r;
    const char* paths[]={"Configurations.standard.teams.1.name","Configurations.standard.teams",
        "a.key","1.key","01.key"," 001 .blank","+01.2","-1","1e1","1e-1","",
        "R..key","a.","a.blank","0","-0","  ","0x10","inf","nan","-","x2","1e","1E",
        "spaces ","no.path","a.b","01","0001.1","1.5","01.4","1e+500","-5e-500",
        "+.1","1\t.key","1e2x","2147483649","4294967296","4294967297","-4294967296",
        "256","1.99e2","0x1p4","0xA","R..blank","9d0","Z"," 1e-1\t","-0e03","001.","R."};
    constexpr U n=sizeof(paths)/sizeof(paths[0]);
    for (U i=0;i<count;++i) {
        std::string path=i%(n+3)<n ? paths[i%(n+3)]:std::to_string(int(i%67)-27);
        if (i%(n+3)==n+1) path+="e-"+std::to_string(i%14);
        if (i%(n+3)==n+2) path="1."+path;
        float value=-15.75f;
        bool numeric=r.Parse(path.c_str(),value);
        U bits;
        std::memcpy(&bits,&value,sizeof(bits));
        std::printf("%u %d.%08x ",i,numeric,bits);
        std::puts(r.Lookup(path.c_str()).c_str());
    }
    return 0;
}
} // namespace luapath
