#pragma once
#include "mainmenu_fixture.h"
#include <array>

namespace optionskeys {
using mainmenu::Check;
using mainmenu::U;
constexpr int count=12;
constexpr char script[]=R"lua(
function build(i)
    actions={}
    lookup={}
    names={A='primary',B='secondary',Ctrl='control',Shift='modifier',Z='last'}
    descriptions={}
    local combinations={'A','B','Ctrl-A','Shift-B','Shift-Ctrl-A','Missing-B','Z','A-Missing','A--B'}
    for n=1,(i*7+3)%43 do
        local key='action'..n
        actions[key]={category='group'..(n%4),order=(n%8)-4.25}
        if n%7~=6 then descriptions[key]='description '..n end
        if n%9~=0 then lookup[key]=combinations[(i+n)%9+1] end
    end
    if i%19==2 then lookup=nil end
    if i%19==9 then actions=nil end
    result=''
end
function import(path)
    if path=='/lua/keymap/keymapper.lua' then
        return {
          GetKeyActions=function(allow) assert(allow==false) result=result..'a' return actions end,
          GetKeyLookup=function(...) assert(select('#',...)==0) result=result..'k' return lookup end
        }
    elseif path=='/lua/keymap/keydescriptions.lua' then
        result=result..'d'
        return {keyDescriptions=descriptions}
    end
    assert(path=='/lua/keymap/properKeyNames.lua')
    result=result..'n'
    return {properKeyNames=names}
end
function LOC(text) return '['..text..']' end
)lua";
inline void Range(int total,int offset,const float* data) {
    std::printf(" %d/%d:%.1f/%.1f/%.1f/%.1f",total,offset,data[0],data[1],data[2],data[3]);
}
inline void Entry(bool visible,const std::string& keys,const std::string& label) {
    std::printf(" %d(%s,%s)",int(visible),keys.c_str(),label.c_str());
}
template<class Probe> int Run(int argc,char** argv) {
    int trials=argc>1?std::atoi(argv[1]):512;
    Probe s;
    for (int i=0;i<trials;++i) {
        s.Start(i);
        s.Update(-1,0);
        s.Dump();
        constexpr std::array<float,12> delta{.5f,1.5f,-.5f,-1.5f,2.75f,8.01f,-12.6f,100.f,-100.f,.01f,99.5f,.2f};
        for (int j=0;j<3;++j) {
            s.Update((i+j)%3,delta[(i/3+j*3)%delta.size()]);
            s.Dump();
        }
        s.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace optionskeys
