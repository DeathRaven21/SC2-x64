#include "camerafocus_native.h"
#include "camcursor_fixture.h"

namespace camfocus {
void Sample(const Trial& t,const HeightMap& heights) {
    Driver d(t,heights);
    auto& c=d.c;
    CursorCase sample{t};
    WorldCursor cursor;
    cursor.valid=t.n&2;
    cursor.feedback={-91.f,77.f,0};
    cursor.position=sample.Cursor();
    cursor.hoveredCommand=t.n;
    auto* entity=static_cast<UserEntity*>(&d.units[0]);
    if (t.n&1) cursor.target.Set(entity);
    if (sample.Active()) c.input.cursor=&cursor;
    if (sample.Alternate()) c.tracking.name="worldcamera";
    c.controller=false;
    c.defeated=sample.Defeated();
    c.lockFocus=c.lockFov=true;
    c.controls.fixedDistance=sample.Fixed();
    c.distance=sample.Distance();
    c.goal=t.point;
    c.Advance(d.terrain,0,0);
    c.SetPointer(sample.X(),sample.Y());
    auto& other=c.OtherView();
    other.SetViewport({2,3},{900,530});
    other.SetFPS(900.f/530);
    other.SetLookAt(sample.Eye(),sample.Target(),{0,1,0});
    Print(c.SnapLine(t.Unit(1),other));
    c.CenterCursor();
    Print(c.Focus());Print(c.goal);Print(cursor.position);
    Print(cursor.feedback.x);Print(cursor.feedback.y);Print(U(cursor.valid));Print(cursor.hoveredCommand);
    Print(c.SnapLine(t.Unit(2),other));
    Print(U(cursor.target.Get()!=nullptr));
    if ((t.n&1) && (cursor.target.Get()!=entity || entity->mWeakHead!=&cursor.target || cursor.target.mNext))
        std::abort();
}
} // namespace camfocus
int main(int argc,char** argv) { return camfocus::Run<Moho::HeightMap>(argc,argv,camfocus::Sample); }