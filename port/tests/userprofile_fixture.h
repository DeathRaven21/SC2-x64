#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace profiletest {
using U=std::uint32_t;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"profile request check at %d\n",line);std::abort(); }
}
constexpr auto setup=R"lua(
local m={}
function import(k) assert(k=='/lua/user/prefs.lua') return m end
function m.CreateProfile(name)
    result=result..' create['..name..']'
    return true
end
function reset(i)
    result=''
    local names={
        {Name='A',NetName='unchanged',SteamId='X'},
        {Name='AAA',NetName='old',SteamId='previous'},
        {Name='Player with long name'},
        {Name='a'},
        {Name='A'},
        {Name=12},
        {NetName='unrelated'}
    }
    local profile={current=4,profiles=names}
    if i%11==1 then profile.profiles=nil
    elseif i%11==2 then profile.profiles={}
    elseif i%11==3 then profile=nil
    elseif i%11==4 then profile.profiles[2].Name='A'
    elseif i%11==5 then profile.profiles[6].Name='12'
    end
    SetPreference('profile',profile)
end
function finish()
    local p=GetPreference('profile')
    if not p then result=result..' no profile' return end
    result=result..' '..p.current
    for i,t in ipairs(p.profiles or {}) do
        result=result..' '..tostring(t.Name)..'/'..tostring(t.NetName)..'/'..tostring(t.SteamId)
    end
end
)lua";
template<class Client> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    Client c;
    c.Script(setup);
    const char* keys[]={"A","a","Player with long name","AAA","12","AA","missing","","unrelated"};
    for (U i=0;i<count;++i) {
        c.Script("reset("+std::to_string(i)+")");
        c.Select(keys[i%9],i*1287338199u,i%7!=2);
        c.Script("finish()");
        std::printf("%u %s\n",i,c.Result().c_str());
    }
    return 0;
}
} // namespace profiletest
