#include "height_map.h"
#include "frustum.h"
#include "../heightlod_fixture.h"

using namespace terrain32;
static void Update(Map& m,int mode,gpg::Rect2i r) {
    U control=0;
    if (mode==0) Call(0x49e170,{0,0,0,0,P(&m)},{U(r.x0),U(r.y0),U(r.x1),U(r.y1)});
    if (mode==1) Call(0x49e200,{0,0,0,0,P(&m)},{P(&control),U(r.x0),U(r.y0),U(r.x1),U(r.y1)});
    if (mode==2) Call(0x49e1d0,{U(r.y0),U(r.x1)},{P(&m),U(r.x0)});
}
static auto Visible(Map& m,gpg::Plane* planes,unsigned n) {
    planes32::Frustum f;
    f.planes.InsertRange(f.planes.mStart,planes,planes+n);
    f.Rebuild();
    gpg::AxisAlignedBox box{};
    Call(0x4a00b0,{P(&f),0,0,0,P(&box),P(&m)});
    return box;
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return heightlod::Run<Map>(argc,argv,Update,Visible);
}
