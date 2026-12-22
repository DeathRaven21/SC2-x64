#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char hitSetup[]=R"(
local fallback=import
local serial=0
local c=moho.control_methods
function import(path)
    if path=='/lua/maui/frame.lua' then
        return {Frame=function()
            serial=serial+1
            local f={}
            assert(InternalCreateFrame(f)==f)
            f.Right:SetValue(91)
            f.Bottom:SetValue(83)
            f.Depth:SetValue(-3)
            local child={}
            assert(InternalCreateText(child,f)==child)
            c.SetName(child,'child'..serial)
            box(child,11,20,41,33,2)
            return f
        end}
    end
    if path=='/lua/keymap/joyNames.lua' then return false end
    if path=='/lua/system/debug/EngineStats.lua' then
        return {Toggle=function(mode) emit(mode) end}
    end
    if path=='/lua/ui/uimain.lua' then return {SetupUI=function() end} end
    return fallback(path)
end
)";
struct HitTrial {
    U n,mouse=0,size=0,convert=0;
    int x,y;
    explicit HitTrial(U i) : n(i) {
        int points[]{-1,0,1,10,11,19,20,22,38,45,51,52,53,80,82,83,90,91,99,100};
        x=points[i%20]+((i/400)%2?0:60);
        y=points[(i/20)%20]+((i/800)%2?10:0);
    }
    void Mouse(int& u,int& v) { ++mouse;u=x;v=y; }
    void Translate(U head,int& u,int& v) {
        Check(u==x && v==y);
        ++convert;
        if (head) { u-=60;v-=10; }
    }
    void Size(U head,int& w,int& h) {
        ++size;
        w=head ? 100:((n/23)%7?100:0);
        h=head ? 90:((n/31)%7?90:-1);
    }
    void Report(U head,float u,float v,U target) const {
        std::printf("%u %u %08x %08x %u ",n,head,Bits(u),Bits(v),target);
    }
    bool Log() const { return n%37==0; }
    void End() const { std::printf(" counts %u %u %u\n",mouse,convert,size); }
};
template<class Host> int HitCases(int argc,char** argv) {
    Host h;
    unsigned n=argc>1?std::atoi(argv[1]):2048;
    for (U i=0;i<n;++i) {
        HitTrial t(i);
        h.Test(t);
        t.End();
    }
    return 0;
}
} // namespace mauitest