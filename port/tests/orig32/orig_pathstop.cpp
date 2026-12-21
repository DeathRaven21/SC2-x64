#include "path_motion.h"
#include "path_spline.h"
#include "height_map.h"
#include "../pathstop_fixture.h"

namespace pathstop {
struct Original : Body {
    terrain32::Map terrain{256,256};
    U st[0x1560/4]{},sim[0xb70/4]{};
    pathspline32::Path path;
    Original() {
        st[0]=P(&terrain);
        st[0x1538/4]=Bits(4.25f);
        sim[0x8d0/4]=P(st);
        raw[0x1ac/4]=P(sim);
    }
    void Stop(const Sample& d) {
        Configure(d);
        st[0x1534/4]=d.wet;
        raw[0x358/4]=d.movement;
        velocity=d.velocity;
        path.mUnknown240=0x1234;
        Call(0x66e500,{0,0,0,0,0,P(&path)},{p,d.type});
        U count=(path.end-path.start)/sizeof(pathspline32::Position);
        Require(count==path.mUnknown244);
        Dump(path,reinterpret_cast<pathspline32::Position*>(path.start),count);
    }
};
} // namespace pathstop
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return pathstop::Run<pathstop::Original>(argc,argv);
}