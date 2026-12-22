#pragma once
#include "mainmenu_fixture.h"

namespace optionssave {
using mainmenu::U;
using mainmenu::Check;
constexpr char script[]=R"lua(
function build(i)
    result=''
    current=1+i%3
    local opts={unchanged=91,flag=23,mode='start',slider=0,title='previous',primary_adapter='original'}
    if i%23==10 then opts=nil end
    profile={current=current,profiles={[current]={Name='Default',options=opts}}}
    if i%29==11 then profile=nil end
end
function set(key,v,flag)
    result=result..' set('..key..','..type(v)..','..tostring(v)..','..tostring(flag)..')'
end
function ignore(v)
    result=result..' ignore('..v..')'
    return 'saved value for '..v
end
function readback()
    if not profile then result=result..' missing' return end
    local opts=profile.profiles[current].options
    if not opts then result=result..' no_options' return end
    for _,key in ipairs({'flag','mode','slider','title','primary_adapter','last','hidden','unchanged'}) do
        local v=opts[key]
        result=result..' '..type(v)..'/'..tostring(v)
    end
end
)lua";
constexpr int count=7;
constexpr const char* keys[]{"flag","mode","slider","title","primary_adapter","last","hidden"};
constexpr int types[]{0,1,1,2,2,0,2};
constexpr int numbers[]{0,-23,34};
constexpr const char* strings[]{"windowed","a longer choice key","other"};
struct Trial {
    int i;
    bool Force() const { return i&1; }
    bool ApplyFlag() const { return i&2; }
    bool Block() const { return i&4; }
    bool HasFile() const { return i&8; }
    bool Restricted() const { return i%7==1; }
    int Views() const { return 1+i/16%3; }
    bool Changed(int j) const { return (i*3+2*j)%5<3; }
    bool Restart(int j) const { return (i+j)%8==2; }
    bool HasSet(int j) const { return (i*7+3*j)%11!=0; }
    bool Filter(int j) const { return (i+j)%2; }
    int Index(int j) const { return (i+j)%3; }
    int Number() const { return i%101-35; }
};
inline Trial trial{};
inline std::string Lookup(const char* table,const char* key) {
    std::string value=std::string(table?table:"global")+"."+key;
    std::printf(" get(%s)",value.c_str());
    return value;
}
inline void Prompt(const char* text,const char* ok) { std::printf(" prompt(%s,%s)",text,ok); }
inline void Save() { std::printf(" save"); }
template<class Probe> int Run(int argc,char** argv) {
    int trials=argc>1?std::atoi(argv[1]):512;
    Probe probe;
    for (int i=0;i<trials;++i) {
        trial={i};
        probe.Start("build("+std::to_string(i)+")");
        probe.Apply();
        std::printf(" |");
        probe.SaveNow();
        probe.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace optionssave
