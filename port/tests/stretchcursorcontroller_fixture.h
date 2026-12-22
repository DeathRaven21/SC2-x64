#pragma once
#include "stretchcursor_fixture.h"

namespace stretchcursor {
inline constexpr const char* commands=R"(
hud={
 RULEUCC_Move={reticle='Move'},RULEUCC_Attack={reticle='Attack'},
 RULEUCC_Patrol={reticle='Attack'},RULEUCC_Stop={reticle='attack'}
}
icons={
 RULEUCC_Move={cursorId='my_move.dds',bitmapId='not_used'},
 RULEUCC_Attack={bitmapId='attack'},
 RULEUCC_Patrol={cursorId='a_very_long_patrol_marker'},
 RULEUCC_Stop={cursorId='',bitmapId='zero'},
 RULEUCC_Guard={bitmapId='guard'},
 RULEUCC_Repair={},
 RULEUCC_Ability={bitmapId='special'}
}
function import(path)
    if path=='/lua/ui/game/commandmode.lua' then
        return { GetCommandMode=function() return modal and 'order' or '',{} end }
    end
    if path=='/lua/ui/game/Commands/orderstable.lua' then return {UIOrdersTable=icons} end
    if path=='/lua/ui/game/reticlesettings.lua' then
        return {reticle_settings={disable_alpha=.125,up_alpha=.75,down_alpha=.375,float_y_offset=2.5}}
    end
    if path=='/lua/ui/paintsettings.lua' then return {} end
    error(path)
end
)";
struct ControllerTrial {
    U i;
    U Mix() const { return i*1664525u+1013904223u; }
    U Mode() const { return i%17==0?1+(i&1):0; }
    U Focus() const { return i%29?0:~0u; }
    U Owner() const { return i%11==0?2:(i/3)&1; }
    bool Reticle() const { return i%4<2; }
    bool Mouse() const { return i%4!=2; }
    unsigned Selected() const { return (i>>2)&7; }
    unsigned Relation() const { return (i>>5)&7; }
    bool Modal() const { return i&256; }
    unsigned State() const { return (i/17)%5; }
    bool A() const { return (i>>9)&1; }
    bool X() const { return (i>>10)&1; }
    bool Y() const { return (i>>11)&1; }
    bool Child() const { return i%3!=0; }
    bool Frame() const { return !Mode() && (i&64); }
    U First() const { return Mix()%9; }
    U Action(U k) const {
        constexpr U actions[]{1,2,4,8,16,64,0x4000000,0x80000000u,256};
        return actions[(First()+k*7)%9];
    }
    U Kind(U k) const { return (i+k)%5?1:4; }
    U Prior() const { return i%9?0x80000000u:Action(1); }
    U Builders() const { return (i/13)%3; }
    bool Builder(unsigned call) const { return ((Mix()>>(call+3))&3)!=0; }
    float WX() const { return float(int(i%43)-17)+.25f; }
    float WZ() const { return float(int(i%17)-5)-.25f; }
    float Top() const { return (i%29)*.5f; }
    int Width() const { return 11+int(i%7); }
    int Height() const { return 9+int(i%5); }
};
inline std::string calls;
inline unsigned queries=0;
inline void Buttons(U mode,U pointer,U visible,U children,int left,int top,int right,int bottom,
                    const char* texture,const std::array<U,12>& opacity) {
    std::printf(" %u.%u/%x/%x/%d,%d,%d,%d/%s/%s",mode,pointer,visible,children,
                left,top,right,bottom,texture,calls.c_str());
    for (auto word:opacity) std::printf(" %08x",word);
}
template<class T> int Controllers(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):4096;
    T sample;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        calls.clear();queries=0;
        ControllerTrial t{i};
        sample.Run(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace stretchcursor
