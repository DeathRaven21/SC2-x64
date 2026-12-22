#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char managerSetup[]=R"(
local old=import
local f,c=moho.frame_methods,moho.control_methods
__EngineStats='initial'
local serial=0
local controls={}
local function create()
    serial=serial+1
    if serial==failIndex then error('missing frame') end
    local id=serial
    local t={}
    function t:OnInit() emit('i'..id) end
    function t:OnDestroy() emit('x'..id) end
    assert(InternalCreateFrame(t)==t)
    controls[id]=t
    return t
end
function import(path)
    if path=='/lua/maui/frame.lua' then return {Frame=create} end
    if path=='/lua/keymap/joyNames.lua' then return false end
    if path=='/lua/keymap/keyNames.lua' then emit('k') return false end
    if path=='/lua/ui/uimain.lua' then return {
        SetupUI=function()
            assert(type(__EngineStats)=='table' and next(__EngineStats)==nil)
            __EngineStats.live=true
            emit('s')
        end,
        OnApplicationResize=function(i,w,h) emit('r'..i..':'..w..','..h) end,
    } end
    if path=='/lua/ui/game/gamemain.lua' then return {OnBeat=function() emit('b') end} end
    return old(path)
end
function populate(n)
    for i=1,n do
        local frame=controls[serial-n+i]
        local head=f.GetTargetHead(frame)
        assert(head==i-1 and frame.Left()==0 and frame.Top()==0)
        emit('h'..head..':'..frame.Width()..','..frame.Height())
        for j=1,2 do
            local t={}
            function t:OnDestroy() emit('d'..head..j) end
            assert(InternalCreateText(t,frame)==t)
            box(t,4*j,3*j,12,10,8-j)
        end
    end
end
)";
template<class Host> int ManagerCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host h;
        const U heads=i%5;
        h.Run(managerSetup);
        h.Begin(i,heads);
        h.Resize(0,120,180);
        h.Clear(0);
        h.Rebuild(0);
        for (U pass=0;pass<2;++pass) {
            char code[80]{};
            bool fail=pass && heads && i%7==2;
            if (fail) {
                std::snprintf(code,sizeof code,"failIndex=%u",2*heads);
                h.Run(code);
            }
            Check(h.Reset(true)==!fail);
            h.Verify(heads,fail);
            h.Run("assert(GetCursor()==nil)");
            if (fail) break;
            std::snprintf(code,sizeof code,"populate(%u)",heads);
            h.Run(code);
            if (heads) {
                Check(!h.Reinitialize());
                for (U j=0;j<heads;++j) {
                    h.Rebuild(j);
                    h.Resize(j,int(600+i+j),int(i*17-j));
                }
                h.Pause(i&1);
                if (!pass) h.Capture(i%heads);
                if (!(i%3)) h.Clear(-1);
                else if (i%3==1) h.Clear(i%heads);
            }
            Check(h.Beat());
            if (!pass) {
                h.Run("cursor={} assert(_c_CreateCursor(cursor,nil,false)==cursor) "
                      "SetCursor(cursor) assert(GetCursor()==cursor)");
                h.TrackCursor();
                if (i%2==0) Check(h.Reset(false));
            }
        }
        h.Finish();
        std::printf("%u %s\n",i,h.Result().c_str());
    }
    return 0;
}
} // namespace mauitest