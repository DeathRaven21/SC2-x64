#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>
#include "../include/gpg/Display.h"

namespace displaysettings {
using U=std::uint32_t;
using Mode=gpg::gal::DisplayMode;
inline U trial;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"display settings %u line %d\n",trial,line);std::abort(); }
}
constexpr auto script=R"lua(
local options={}
function import(path)
    assert(path=='/lua/ui/options/optionslogic.lua')
    return options
end
local function key(k) return type(k)..'='..tostring(k) end
function options.SetCustomData(name,setting,default)
    local r=' '..name..'('..key(default)..')'
    for i,state in ipairs(setting.states) do
        r=r..'['..i..':'..key(state.key)..':'..state.text..']'
    end
    result=result..r
end
)lua";
inline bool Windowed() { return trial&1; }
inline bool Allow() { return trial%3!=1; }
inline int Graphics() { return int((trial/3)%6)-1; }
inline int Shadows() { return int((trial/7)%6)-1; }
inline int Water() { return int((trial/11)%6)-1; }
inline U Pixel() { return 7+trial%5; }
inline U Class() { std::printf(" Class");return trial%4; }
inline U Anisotropy() {
    std::printf(" Caps");
    constexpr U values[]{0,1,2,3,4,7,8,15,16,17,32};
    return values[trial%11];
}
inline void Context() { std::printf(" Context"); }
inline void Modes(unsigned index,std::vector<Mode>& out) {
    Check(index<2 && Allow() && (!index || !Windowed()));
    std::printf(" Modes%u",index);
    U count=(trial+7*index)%22;
    for (U i=0;i<count;++i) {
        constexpr Mode values[]{{1920,1080,60},{1024,768,60},{1920,1080,75},{960,1024,60},
            {1920,1080,60},{1024,768,59},{1024,720,60},{1800,1079,120},{1920,1080,60},
            {1540,800,0},{~0u,1080,75},{25600,14400,240},{1024,768,60},{1920,1080,~0u}};
        auto m=values[(i+trial*3+index)%14];
        out.push_back(m);
    }
}
inline std::vector<gpg::gal::SampleMode> Samples() {
    static const gpg::gal::SampleMode samples[]{{2,0,"2x"},{4,5,"4x + extra samples"},{8,13,"8x"},{0,63,"Wide"},{1,0,"1"}};
    return {samples,samples+(trial/5)%6};
}
template<class T> int Run(int argc,char** argv) {
    T target;
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (trial=0;trial<count;++trial) {
        std::printf("%u",trial);
        auto s=target.Options();
        Check(s.find("primary_adapter(")!=std::string::npos && s.find("anisotropic_filtering(")!=std::string::npos);
        std::puts(s.c_str());
    }
    return 0;
}
} // namespace displaysettings
