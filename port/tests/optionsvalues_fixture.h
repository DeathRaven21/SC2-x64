#pragma once
#include "mainmenu_fixture.h"
#include <array>

namespace optionsvalues {
using mainmenu::U;
using mainmenu::Check;
constexpr int pageCount=5,items=6;
constexpr const char* names[]{"check","value","string","videoadv_step","missing_widget","other"};
constexpr char script[]=R"lua(
function build(i)
    local function states(keys)
        local s={}
        for j,key in ipairs(keys) do s[j]={key=key,text='label '..j..'/'..tostring(key)} end
        return {states=s}
    end
    local pages={'controls','ui','sound','video','ignored'}
    local group=pages[math.floor(i/2)%5+1]
    local strings={'','first key','a much longer string option','repeat','repeat'}
    local function cb() end
    local options={
        {key='flag',default=i%3==1,custom=states({true,false,i%5==2}),
         ui_control='check',joy_control='check',set=cb,update=cb,restart=i%4==1},
        {key='number',default=i%7-3,custom=states({2,-3,0,2,-1,3}),tooltip_key='numeric',
         ui_control='value',joy_control='value',ignore=cb,restart=false},
        {key='string',default=strings[i%5+1],custom=states(strings),set=cb,
         ui_control='string',joy_control='string',tooltip_key='a tooltip key longer than 15 bytes'},
        {key='slider',default=i%75-30,custom={min=-38,max=46,inc=2},update=cb,
         ui_control='videoadv_step',joy_control='videoadv_step'},
        {key='unused',default=33,custom={min=0,max=100,inc=1,inc_360=10},
         ui_control='absent',joy_control='missing_widget'},
        {key='other',default=false,custom=states({false,true}),ui_control='other'}
    }
    if i%4<2 then options[4].custom.inc_360=7 end
    if i%13==4 then options[3].ui_control='check' end
    if i%7==1 then options[2].joy_control=nil end
    if i%9==5 then options[2].ui_control=nil end
    if i%11==3 then options[5]=nil options[6]=nil end
    if i%17==0 then options={} end
    if i%29==12 then options=nil end
    config={[group]={items=options}}
    local prefs={}
    if i%5~=3 then prefs.flag=i%7==3 end
    if i%5~=2 then prefs.number=(i+3)%8-4 end
    if i%5~=1 then prefs.string=strings[math.floor(i/2)%5+1] end
    if i%5~=0 then prefs.slider=(i+10)%81-33 end
    profile={current=0,profiles={[1+i%3]={Name='Default',options=prefs}}}
    exists=i%11~=3
    result=''
end
function import(path)
    if path=='/lua/user/prefs.lua' then
        return {
          ProfilesExist=function() result=result..'E' return exists end,
          CreateProfile=function(name) result=result..'C'..name end
        }
    end
    assert(path=='/lua/ui/options/options.lua')
    result=result..'O'
    return {options=config}
end
function LOC(id) return '<'..id..'>' end
)lua";
inline std::string Script(int i) { return "build("+std::to_string(i)+")"; }
inline void Value(const char* key,const char* group,int type,int d,int dn,int pos,int n,
                  int lo,int hi,int step,int bar,int label,int set,int ignore,int update,
                  const char* tip,bool changed,bool pending,bool restart) {
    std::printf(" [%s/%s/%d %d:%d %d:%d %d-%d+%d %d:%d %d%d%d %s %d%d%d]",key,group,type,d,dn,pos,n,
                lo,hi,step,bar,label,set,ignore,update,tip,int(changed),int(pending),int(restart));
}
inline void Choice(const char* label,const char* key,int n,bool flag) {
    std::printf(" {%s/%s/%d/%d}",label,key,n,int(flag));
}
template<class Probe> int Run(int argc,char** argv) {
    int trials=argc>1?std::atoi(argv[1]):512;
    Probe probe;
    for (int i=0;i<trials;++i) {
        probe.Load(i);
        probe.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace optionsvalues
