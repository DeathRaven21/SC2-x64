#pragma once
#include "float_fixture.h"
#include <string>
#include <cstring>

namespace unitctrl {
using U=std::uint32_t;
constexpr U target=37;
inline constexpr const char* init=R"(
brain={}
other={}
actor={}
actor2={}
data={a=17}
result=''
local function mark(v) result=result..v..';' end
function brain:AbandonedByPlayer() mark('abandon') end
function brain:OnPlayBusyStagingPlatformsVO() mark('busy') end
function brain:OnPlayNoStagingPlatformsVO() mark('none') end
function actor:OnPaused() mark('paused') end
function actor:OnUnpaused() mark('unpaused') end
function actor:OnStartRepeatQueue() mark('start') end
function actor:OnStopRepeatQueue() mark('stop') end
function actor:OnScriptBitSet(i) mark('set'..i) end
function actor:OnScriptBitClear(i) mark('clear'..i) end
function sent(d) mark('execute'..d.a) end
function import(path)
    mark(path)
    return {DoCallback=function(name,d,selected)
        mark(name..d.a)
        if not selected then mark('nil') return end
        mark(selected[1]==actor and 'A' or selected[1]==actor2 and 'B' or 'empty')
        if selected[2]==actor2 then mark('both') end
    end}
end
)";
struct Sample {
    U kind,flags,player,mask,commands,toggles,scriptBits,fire,sel;
    bool blocked,cheats,dead,repeat;
    std::string name,value;
    explicit Sample(U i) {
        floats::Random r{0x87c0c0+i};
        kind=i%16;flags=r.Next();player=r.Next()%4;mask=r.Next()&15;
        if (i%5) mask|=1<<player;
        if (kind>=12 && kind<14 && (r.Next()&1)) mask=1<<player;
        blocked=r.Next()%13==0;cheats=r.Next()%3;dead=r.Next()%9==0;
        commands=(r.Next()%3)?0x100000:0;toggles=r.Next();
        scriptBits=r.Next();fire=r.Next()%3;sel=r.Next()%8;repeat=r.Next()%3==0;
        static const char* names[]{"SetFireState","SetAutoMode","SetAutoSurfaceMode","SetRepeatQueue",
            "SetPaused","CustomName","ToggleScriptBit","PlayNoStagingPlatformsVO",
            "PlayBusyStagingPlatformsVO","Unknown","sent","cb","leave","quit","cb","cb"};
        static const char* states[]{"ReturnFire","HoldFire","HoldGround","FIRESTATE_HoldFire","Mix","HoldGround"};
        static const char* values[]{"true","false","TRUE","faLse","1",""};
        if (kind==6 && (i&16)) toggles=~0u;
        name=names[kind];
        if (kind<10 && (r.Next()&1)) name[0]+=32;
        value=values[r.Next()%6];
        if (!kind) value=states[r.Next()%6];
        if (kind==5) value=std::string(r.Next()%35,char('A'+i%25));
        if (kind==6) value=std::to_string(int(r.Next()%40)-3)+"x";
    }
};
inline void Show(U v) { std::printf("%x,",v); }
inline void Text(const std::string& s) { std::printf("[%s]",s.c_str()); }
template<class Engine> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    Engine e;
    for (U i=0;i<n;++i) {
        Sample x(i);
        e.Fire(x);
        std::putchar('\n');
    }
    return 0;
}
} // namespace unitctrl
