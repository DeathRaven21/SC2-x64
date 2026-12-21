#include "../src/moho/HeightMap.h"
#include "../src/moho/BackgroundTask.h"
#include "../src/moho/Frustum.h"
#include "heightlod_fixture.h"

using Moho::HeightMap;
static void Update(HeightMap& m,int mode,gpg::Rect2i r) {
    Moho::CBackgroundTaskControl control;
    if (mode==0) m.UpdateErrors(r);
    if (mode==1) m.UpdateErrors(control,r);
    if (mode==2) m.UpdateRowErrors(r.x0,r.y0,r.x1);
}
static auto Visible(HeightMap& m,gpg::Plane* planes,unsigned n) {
    Moho::draw::Frustum f;
    f.planes.InsertRange(f.planes.begin(),planes,planes+n);
    f.Rebuild();
    return m.VisibleBounds(f);
}

int main(int argc,char** argv) {
    HeightMap test(4,4);
    Moho::SBackgroundTaskState task("test",{},nullptr);
    task.mAbort=true;
    Moho::CBackgroundTaskControl control;
    control.mState=&task;
    try { test.UpdateErrors(control,{0,0,4,4}); return 3; }
    catch (const Moho::XBackgroundTaskAborted&) {}
    return heightlod::Run<HeightMap>(argc,argv,Update,Visible);
}
