#include "shape_batch.h"
namespace shapes {
struct Rect { float x0,y0,x1,y1; };
struct Point { float x,y; };
}
#include "../quadprim_fixture.h"

namespace shapes {
void Test(Session& batch,const Case& t) {
    using floats::Bits;
    U b=P(&batch),r=P(&t.rect),uv=P(&t.uv),c=P(&t.clip),p=P(&t.pivot),angle=Bits(t.angle);
    auto point=t.origin;
    Call(0x45b420,{P(&point),p},{angle});
    floats::Print(point);
    Call(0x45adb0,{0,r,uv,0,t.color},{b,c});
    Call(0x45b4a0,{0,p,uv,0,r,t.color},{b,c,angle,Bits(t.uvAngle),P(&t.uvPivot)});
    Call(0x45bfd0,{0,p,r,0,uv,t.color},{b,c,angle});
    batch.Flush();
    Call(0x45b0f0,{c,t.color,0,0,0,r},{b,uv});
    batch.Flush();
    struct Terrain { const std::uint16_t* data; int width,height; } h{t.heights,12,7};
    U origin=P(&t.origin),x=P(&t.x),y=P(&t.y),u=P(&t.u);
    for (U terrain:{0u,P(&h)}) {
        Call(0x45c670,{y,x,0,0,0,0,Bits(t.thickness)},
             {b,origin,t.color,terrain,Bits(t.minHeight),Bits(t.maxDifference)});
        batch.Flush();
    }
    Call(0x45d100,{},{b,origin,x,y,u,P(&t.v),t.color,t.segments,Bits(t.sweep)});
    batch.Flush();
    Call(0x45d520,{0,u},{b,origin,Bits(t.thickness)});
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    shapes::InitShapes();
    return shapes::Run(argc,argv);
}
