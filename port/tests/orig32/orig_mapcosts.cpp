#include "bdf.h"
#include "ai_marker.h"
#include "navigation_agent.h"
#include "path_obstacles.h"
#include "../mapcosts_fixture.h"

namespace mapcosts {
using bvser32::Word;
static void __cdecl Once(void*,void*) {}
static stats32::Text* __thiscall Resolve(void*,stats32::Text* out,const char* name,U flag) {
    Require(!flag);
    stats32::Init(*out,Virtual(name).c_str());
    return out;
}
struct Original {
    U sim[0xb70/4]{},map[0x1578/4]{},vm[4]{},vt=P(vm),disk[24]{};
    Reader input;
    Original() {
        vm[3]=P(reinterpret_cast<void*>(Resolve));
        disk[0x58/4]=P(&vt);
        Word(0x18ca488)=P(disk);
        HookJump(0x47b920,reinterpret_cast<void*>(Once));
        Word(0x1527ca0)=Word(P(&input));
        sim[0x8d0/4]=P(map);
    }
    void Sample(const Case& d) {
        U field[]{P(d.heights.data()),d.w+1,d.h+1};
        map[0]=P(field);map[0x1534/4]=d.hasWater;map[0x1538/4]=Bits(d.elevation);
        Bytes occupancy(0x50178);
        auto o=P(occupancy.data());
        Require(Call(0x83c030,{},{o,P(sim)})==o);
        sim[0x928/4]=o;
        Require(Word(o)==P(sim) && (Word(o+0x50174)&1));
        for (U at:{o+0x50138,o+0x5014c,o+0x50160})
            d.CheckBits(reinterpret_cast<U*>(Word(at)),Word(at+4),Word(at+8),Word(at+12),Word(at+16));
        U manager=0;
        Call(0xb4dae0,{0,0,0,0,P(&manager)});
        sim[0x92c/4]=P(&manager);
        Call(0x83b9c0,{},{P(sim),P(source)});
        U count=(Word(manager+16)-Word(manager+12))/4;
        Require(count==(Word(manager+8)-Word(manager+4))/4);
        if (count) Require(Word(0x18ca514)==count-1);
        std::printf("%u %u",Word(0x18ca50d)&255u,count);
        for (U j=0;j<count;++j) {
            for (U base:{Word(manager+12),Word(manager+4)}) {
                U at=Word(Word(base+j*4));
                Require(Word(at+4)==d.w*d.h);
                d.Layer(reinterpret_cast<const std::uint8_t*>(Word(at+12)),Word(at)&65535,Word(at)>>16);
            }
        }
        std::puts("");
        Call(0xb4db50,{0,0,0,0,0,P(&manager)});
        Call(0x83c1b0,{},{o});
    }
};
} // namespace mapcosts
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    nav32::Redirect();pathstamp32::Prepare();
    HookJump(0xbbb800,reinterpret_cast<void*>(std::realloc));
    return mapcosts::Run<mapcosts::Original>(argc,argv);
}
