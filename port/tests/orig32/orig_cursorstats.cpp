#include "statvalues.h"
#include "height_map.h"
#include "../cursorstats_fixture.h"

namespace cursorstats {
struct Original {
    terrain32::Map heights{side,side};
    stats32::Engine stats{};
    U camera[0xbac/4]{},widget[0x7d4/4]{},session[14]{},view[14]{},map[2]{},grid=P(&heights);
    U old=*reinterpret_cast<U*>(0x18cb204);
    Original() {
        Init(heights.Data());
        Call(0x40b790,{},{P(&stats)});
        *reinterpret_cast<U*>(0x18cb204)=P(&stats);
        widget[0x15c/4]=P(camera);
        camera[0]=0x1393e24;
        widget[0x7d0/4]=P(session);
        session[13]=P(view);
        view[13]=P(map);
        map[1]=P(&grid);
    }
    ~Original() {
        *reinterpret_cast<U*>(0x18cb204)=old;
        std::memset(reinterpret_cast<void*>(0x18f95fc),0,28);
        Call(0x40b8b0,{0,0,0,0,P(&stats)});
    }
    void Step(const Sample& s) {
        std::strcpy(reinterpret_cast<char*>(camera+0x5cc/4),s.name);
        camera[0x5e0/4]=15;
        camera[0xb98/4]=floats::Bits(s.focus);
        camera[0xb70/4]=floats::Bits(s.distance);
        std::memcpy(camera+0xb1c/4,s.metric,sizeof s.metric);
        U hit[9]{U(s.valid)};
        std::memcpy(hit+1,s.position,12);
        Call(0xc209c0,{},{P(widget),P(hit)});
    }
    stats32::Node* Root() { return stats.Root(); }
    void Pulse() {
        stats32::SetMode(*stats32::Lookup(stats,"Camera_Cursor_Position"),1);
        stats32::SetMode(*stats32::Lookup(stats,"Minimap_FocusDistance"),1);
    }
};
} // namespace cursorstats

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    stats32::PrepareValues();
    cursorstats::Run<cursorstats::Original>(argc,argv);
}
