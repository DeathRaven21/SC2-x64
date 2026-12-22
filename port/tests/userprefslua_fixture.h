#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace prefslua {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"prefs lua check failed at %d\n",line);std::abort(); }
}
struct Trial {
    U index;
    U Count() const { return index%9; }
    U Type(U i) const { return 1+(index/9+i*3)%16; }
    U Quality(U i) const { return (index*13+i)%32; }
    std::string Source() const {
        return "local i="+std::to_string(index)+R"(
local fallback={i}
local name='test.option'
local function row(k)
    return {Name='Name-'..k,options={zoom=k/8,flag=k%3==1,mode={k,'full',false}}}
end
local profile={current=i%2+1,profiles={row(i+1),row(i+2)}}
assert(select('#',SetPreference('profile',profile))==0)
profile.profiles[1].options.zoom=-1
profile.profiles[2].options.zoom=-2
local mode=GetOptions('mode')
mode[2]='edited'
local picked=GetPreference('profile.current')
local copy=GetPreference('profile.profiles',{})
copy[picked].Name='changed'
local key='profile.profiles.'..picked
local value=GetPreference(key..'.Name')
local first=GetOptions('mode.1')
local flag=GetOptions('flag')
local quality=GetAntiAliasingOptions()
result=value..' '..first..' '..GetOptions('zoom')..' '..tostring(flag)..' '..GetOptions('mode.2')
       ..' '..type(quality)..' '..GetStorageDevice()..' '..tostring(HaveRoomToSavePreferences())
if quality then
    for k,v in ipairs(quality) do result=result..' '..k..'/'..v end
end
SetPreference(name,false)
assert(GetPreference(name,true)==false)
SetPreference(name,nil)
assert(GetPreference(name,fallback,42)==fallback)
assert(select('#',GetPreference(name))==1 and GetPreference(name)==nil)
assert(select('#',GetOptions('missing'))==1 and GetOptions('missing')==nil)
if i%4~=0 then
    assert(select('#',SavePreferences())==0)
    if i%2==0 then SavePreferences() end
end
)";
    }
};
template<class Client> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    Client client;
    for (U i=0;i<count;++i) {
        std::string text=client.Eval({i});
        bool flag=client.Pending();
        Check(flag==(i%4!=0));
        std::printf("%u %s pending=%d\n",i,text.c_str(),flag);
        client.Clear();
        Check(!client.Pending());
    }
    return 0;
}
} // namespace prefslua
