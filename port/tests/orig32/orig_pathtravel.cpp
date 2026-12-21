#include "path_motion.h"
#include "path_spline.h"
#include "height_map.h"
#include "spatial_entities.h"
#include "../pathtravel_fixture.h"
#include <array>

namespace pathtravel {
static unsigned warnings=0;
static void __cdecl Log(const char* message,...) {
    Require(!std::strcmp(message,"Attempting to generate path spline for a dead unit!!!"));
    ++warnings;
}
struct Original : Body {
    terrain32::Map terrain{256,256};
    U st[0x1578/4]{},sim[0xb70/4]{};
    U army[0x198/4]{},vtable[48]{};
    pathspline32::Path path;
    spatial32::Space grid{256,256};
    std::array<U,0x50178/4> space{};
    unsigned char cells[256*256]{};
    U BitsAt(U i) const { return P(space.data())+0x50138+20*i; }
    Original() {
        st[0]=P(&terrain);
        st[4]=st[5]=256;
        st[0x1538/4]=Bits(4.25f);
        st[0x1428/4]=P(cells);
        st[0x142c/4]=st[0x1430/4]=256;
        sim[0x8d0/4]=P(st);
        sim[0x928/4]=P(space.data());
        space[0]=P(sim);
        std::memcpy(space.data()+1,grid.grid,sizeof grid.grid);
        for (U index:{0,1}) Call(0xb5a790,{BitsAt(index),256},{256});
        methods[11]=0x7947b0;
        army[0]=P(vtable);
        vtable[47]=0x80b870;
        raw[0x1ac/4]=P(sim);
        raw[0x1b0/4]=P(army);
        raw[0x19c/4]=P(blueprint);
        raw[0x154/4]=1;
        blueprint[0xb0/4]=Bits(1.f);
        blueprint[0xb8/4]=Bits(2.f);
    }
    ~Original() { for (U index:{0,1}) Call(0xb5a800,{0,BitsAt(index)}); }
    void Travel(const Sample& d) {
        Configure(d);
        st[0x1534/4]=d.wet;
        raw[0x358/4]=d.movement;
        velocity=d.velocity;
        blueprint[0x728/4]=Bits(d.backup);
        blueprint[0x74c/4]=Bits(d.offset);
        std::memcpy(blueprint+0xdc/4,&d.footprint,16);
        reinterpret_cast<unsigned char*>(raw)[0x18d]=d.dead;
        warnings=0;
        d.Set(path);
        Call(0x66ee10,{p},{P(&path),P(&d.goal),d.type,d.restart});
        Require(warnings==unsigned(d.dead));
        U count=(path.end-path.start)/sizeof(pathspline32::Position);
        Require(count==path.mUnknown244);
        Dump(path,reinterpret_cast<pathspline32::Position*>(path.start),count);
    }
};
} // namespace pathtravel
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xb7d2b0,reinterpret_cast<void*>(pathtravel::Log));
    spatial32::Prepare();
    return pathtravel::Run<pathtravel::Original>(argc,argv);
}