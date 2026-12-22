#include "shape_batch.h"
#include "../src/moho/UIStatusBar.h"
#include "uistatusbar_fixture.h"

namespace shapes {
void Test(Session& batch,const BarCase& t) {
    Moho::ui::UIStatusBar b;
    b.opacity=t.opacity;
    b.step=t.step;
    b.color=t.color;
    b.adjustUV=t.adjustUV;
    b.direction=t.dir;
    b.SetValue(t.value);
    b.Draw(batch,{t.x,t.y,t.x+t.w,t.y+t.h},t.textured);
    floats::Print(b.fill);
    floats::Print(b.uv);
    floats::Print(b.left.angle);
    floats::Print(b.right.angle);
    floats::Print(b.left.uv);
    floats::Print(b.right.uv);
    floats::Print(b.left.pivot);
    floats::Print(b.right.pivot);
    std::puts("");
}
} // namespace shapes
int main(int argc,char** argv) { return shapes::Run(argc,argv); }
