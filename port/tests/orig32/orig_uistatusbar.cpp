#include "shape_batch.h"
#include "../uistatusbar_fixture.h"

namespace shapes {
struct Rect { float x0=0,y0=0,x1=1,y1=1; };
struct Pivot { float x=0,y=0; };
struct Bar {
    U pad00[2]{};
    int x0,x1,y0,y1;
    U pad18[26]{};
    float opacity;
    int direction;
    U adjustUV;
    Rect uv;
    U sheet,shared=0;
    float fill,step;
    U color,padB0=0;
    float left=0,right=0;
    Rect uvLeft,uvRight;
    Pivot pivotLeft,pivotRight;
};
static_assert(offsetof(Bar,fill)==0xa4 && sizeof(Bar)==0xec);
static void __stdcall BindSheet(U,U,U) {}
static U* White(U* out,U) { out[0]=out[1]=0;return out; }
static void __stdcall BindTexture(U) {}
void Test(Session& batch,const BarCase& t) {
    Bar b{};
    b.x0=t.x;b.y0=t.y;b.x1=t.x+t.w;b.y1=t.y+t.h;
    b.opacity=t.opacity;b.direction=t.dir;b.adjustUV=t.adjustUV;
    b.sheet=t.textured?P(&b):0;b.step=t.step;b.color=t.color;
    Regs regs{P(&b)};
    regs.xmm1=floats::Bits(t.value);
    Call(0xb25750,regs);
    Call(0xb24cf0,{0,P(&b)},{P(&batch)});
    floats::Print(b.fill);
    floats::Print(b.uv);
    floats::Print(b.left);
    floats::Print(b.right);
    floats::Print(b.uvLeft);
    floats::Print(b.uvRight);
    floats::Print(b.pivotLeft);
    floats::Print(b.pivotRight);
    std::puts("");
}
} // namespace shapes
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    shapes::InitShapes();
    HookJump(0x43ad00,reinterpret_cast<void*>(&shapes::BindSheet));
    HookJump(0x44d3d0,reinterpret_cast<void*>(&shapes::White));
    HookJump(0x43a9d0,reinterpret_cast<void*>(&shapes::BindTexture));
    return shapes::Run(argc,argv);
}
