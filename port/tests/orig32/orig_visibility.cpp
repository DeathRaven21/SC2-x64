#include "spatialquery.h"
#include "frustum.h"
#include "../visibility_fixture.h"
#include <cstddef>

namespace tree {
struct CameraFields {
    char prefix[0x13c]{};
    gpg::Vector3 z;
    char pad[0x360-0x148]{};
    planes32::Frustum world;
    float lod=0;
    gpg::Vector4 width{},scaled{};
};
static_assert(offsetof(CameraFields,scaled)==0x534);
struct OriginalView : OriginalQuery {
    void VisibilityChecks(const View& v,U flags,int i) {
        CameraFields camera;
        auto& f=camera.world;
        f.planes.InsertRange(f.planes.mStart,v.planes,v.planes+v.n);
        f.Rebuild();
        camera.z={-v.direction.x,-v.direction.y,-v.direction.z};
        camera.scaled=v.span;
        auto mask=Call(0x537410,{P(&v.direction)});
        Check(mask==((Bits(v.direction.x)>>31)|((Bits(v.direction.y)>>31)<<1)|((Bits(v.direction.z)>>31)<<2)));
        gpg::AxisAlignedBox box{{1,2,3},{4,5,6}};
        gpg::Vector3 point{};
        Call(0x537460,{0,mask,P(&box)},{P(&point)});
        for (int j=0;j<3;++j) Check(point[j]==((mask>>j)&1 ? box.high[j] : box.low[j]));
        std::printf("%d",i);
        Out<U> out;
        auto emit=[&](U n) {
            Check(n==U(out.last-out.first));
            Digest h;
            out.Record(h);
            std::printf(" %u/%08x",n,h.word);
            out.last=out.first;
        };
        emit(Call(0x534f00,{0,0,0,0,0,P(&out)},{P(db),P(&v.limit)}));
        emit(Call(0x534f50,{},{P(db),flags,P(&f),P(&out)}));
        emit(Call(0x534fe0,{0,0,0,0,0,P(&f)},{P(db),flags,P(&v.direction),P(&v.span),P(&out)}));
        emit(Call(0x535070,{0,0,0,0,0,P(&f)},{P(db),flags,P(&v.limit),P(&v.direction),P(&v.span),P(&out)}));
        emit(Call(0x535100,{P(&camera),P(&out)},{P(db),flags}));
        emit(Call(0x535170,{P(&camera),P(&out)},{P(db),flags,P(&v.limit)}));
        std::puts("");
    }
};
} // namespace tree
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return tree::Visibility<tree::OriginalView>(argc>1 ? std::atoi(argv[1]) : 4096);
}
