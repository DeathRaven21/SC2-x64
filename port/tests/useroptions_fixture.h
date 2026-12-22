#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace optiontest {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"option check at %d\n",line);std::abort(); }
}
constexpr auto script=R"lua(
local profile,number,entry
local prefs,options={},{}
function import(path)
    if path=='/lua/user/prefs.lua' then result=result..'p' return prefs end
    if path=='/lua/ui/options/optionslogic.lua' then result=result..'o' return options end
    error(path)
end
function prepare(i)
    result=''
    profile=nil
    if i%3==1 then profile={Name='Existing '..i} end
    if i%3==2 then profile={Name='Long existing profile name '..i} end
    local numbers={i-90.75,3.25-i,'  -9.75 ','invalid',0,0.5,'0x5a',false,true,{},'3e3'}
    number=numbers[i%11+1]
    entry=({i,'', 'very long series of symbols and spaces '..i,'12.75'})[i%4+1]
    first={key=i}
    second=({false,first,0,{other=-i},'stable'})[i%5+1]
end
function prefs.GetOption(key)
    result=result..'g'..key
    if key=='text' then return entry,'extra' end
    if key=='missing' then return end
    return number
end
function options.Apply(value)
    assert(value==true)
    result=result..'a'
    return 'ignored'
end
function options.SetCustomData(key,a,b)
    assert(a==first and b==second)
    a.changed=key
    result=result..'d'..key
    return first
end
function prefs.ProfilesExist()
    result=result..'e'
    return profile~=nil
end
function prefs.CreateProfile(name)
    result=result..'c'..name
    profile={Name=name}
    return false
end
function prefs.GetCurrentProfile()
    result=result..'n'
    return profile
end
)lua";
template<class Client> int Run(int argc,char** argv) {
    Client c;
    c.Script(script);
    int total=argc>1?std::atoi(argv[1]):512;
    for (int n=0;n<total;++n) {
        auto label="Local "+std::to_string(n);
        c.Script("prepare("+std::to_string(n)+")");
        int value=c.Integer("integer");
        U bits=c.Number("number");
        auto text=c.Text();
        bool flag=c.Boolean("flag"),missing=c.Boolean("missing");
        auto before=c.Name();
        c.Create(label.c_str());
        c.Create("duplicate");
        c.Apply();
        c.Custom(label.c_str());
        auto after=c.Name();
        c.Script("assert(first.changed=='"+label+"')");
        std::printf("%d %08x %d%d <%s> <%s> <%s> %s\n",value,bits,flag,missing,
                    text.c_str(),before.c_str(),after.c_str(),c.Result().c_str());
    }
    c.Errors();
    return 0;
}
} // namespace optiontest
