#pragma once
#include "maui_host.h"
#include "float_fixture.h"

namespace mauitest {
inline constexpr char advanceSetup[]=R"(
local old=import
local c=moho.control_methods
local serial=0
local function create()
    serial=serial+1
    local index=serial
    local f={}
    assert(InternalCreateFrame(f)==f)
    local child={}
    function child:OnFrame(dt)
        local list=__EngineStats.Children
        local value=list and list[1].Value or 0
        emit('f'..index..':'..(dt~=dt and 'nan' or tostring(dt))..':'..value)
    end
    assert(InternalCreateText(child,f)==child)
    c.SetNeedsFrameUpdate(child,true)
    return f
end
function import(path)
    if path=='/lua/maui/frame.lua' then return {Frame=create} end
    if path=='/lua/keymap/joyNames.lua' then return false end
    if path=='/lua/ui/uimain.lua' then return {SetupUI=function() end} end
    return old(path)
end
function stats()
    for _,n in ipairs(__EngineStats.Children) do
        emit(n.Name..'='..(n.Value or 'nil'))
    end
end
)";
inline constexpr U pulseModes[]{0,1,0x7fffffff};
inline void Trace(U i,U elapsed,U age,int frame,int now,int prev,U history,U at,U sample) {
    std::printf("%u %08x %08x %08x %d %d %u %08x %08x ",i,elapsed,age,U(frame),now,prev,history,at,sample);
}
template<class Test> int AdvanceCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Test t;
        t.Run(advanceSetup);
        t.Begin(i);
        const float dt[]={0.f,-0.f,.125f,.3f,-.8f,1.f/60.f,7.f,12.f,
                          floats::FromBits(i&1?0x7fa52114:0xffa54321)};
        for (U j=0;j<5;++j) {
            t.Run("result=''");
            t.Step(i+j,dt[i%9==j?8:(i+3*j)%8]);
            if (i%4) t.Run("stats()");
            std::printf("%s\n",t.Result().c_str());
        }
        t.Finish();
    }
    return 0;
}
} // namespace mauitest