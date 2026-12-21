#include "cd3d_probe.h"

namespace device_test {
static void NoDevice() {
    device.Slot00();
    device.SlotF0(); device.SlotF4(); device.SlotF8(); device.SlotFC();
    device.ApplyCursor();
    device.ShowCursor(false);
    device.SetColorWrite(true,false);
    device.BlankFrame();
    Check(!device.SetCursor({},{}));
    Trace('Z',bool(device.GetRenderer()),device.GetThreadId(),device.Width(0),device.Height(0),
          device.OnDeviceThread(),device.mCursorVisible);
}
static U Adapter(U i, U vendor, U id) {
    auto& h = renderer->c.heads[i];
    h.vendorId = vendor;
    h.deviceId = id;
    return device.AdapterClass(i);
}
static void Display(U i, U w, U h) {
    renderer->c.heads[i].mode = {w,h,60};
    auto size = device.Size(i);
    Trace('V',device.Width(i),device.Height(i),size.x,size.y,floats::Bits(device.AspectRatio(i)),
          device.GetThreadId() == GetCurrentThreadId(),device.OnDeviceThread());
}
static void Cursor(U i, int x, int y, bool visible) {
    device.ApplyCursor();
    device.ShowCursor(visible);
    bool result = device.SetCursor({x,y},sheets[i]);
    auto& c = device.mCursor;
    Trace('k',device.mCursorVisible,result,c.hotspot.x,c.hotspot.y,Id(c.texture));
}
static void Frame(View v, U i, U argb, float z, U mask, U flags) {
    device.SetViewport({v.x,v.y},{v.w,v.h},v.lo,v.hi);
    CD3DDevice::Pair p{},s{};
    float lo{},hi{};
    device.GetViewport(p,s,lo,hi);
    Trace('G',p.x,p.y,s.x,s.y,floats::Bits(lo),floats::Bits(hi));
    device.SetColorWrite(flags & 1,flags & 2);
    device.SetBlankFrame(flags & 4);
    device.SetColor((flags & 2) ? device.DefaultColor() : device.HeadColor(i));
    device.SetDepth((flags & 2) ? device.DefaultDepth() : device.HeadDepth(i));
    auto color = device.GetColor();
    auto depth = device.GetDepth();
    bool clear = (flags & 2) != 0;
    if (flags & 4) device.BeginScene();
    device.BeginScene(i,clear,argb,z,mask);
    device.BeginScene(*color,*depth,!clear,argb,z,mask);
    device.Clear(i,!clear,argb,z,mask);
    device.Clear(*color,*depth,clear,argb,z,mask);
    device.BeginScene();
    Trace('F',device.mBlankFrame,device.mInScene);
    device.EndScene();
    device.EndScene();
    device.BlankFrame();
    Trace('f',device.mInScene);
}
static void Draws(const Batch& b) {
    Geometry<ID3DVertexSheet> vertices(1,b.vertices);
    Geometry<ID3DIndexSheet> indices(2,b.indices);
    VertexRange v{&vertices,int(b.base),b.first,b.last};
    IndexRange i{&indices,b.index,b.indices};
    Check(device.Draw(v,b.topology));
    device.Bind(vertices,indices);
    Check(device.mVertices == &vertices && device.mIndices == &indices);
    Check(device.DrawIndexed(b.vertices,b.base,b.indices,b.index,b.topology));
    device.Unbind();
    Check(!device.mVertices && !device.mIndices);
    Check(device.DrawIndexed(v,i,b.topology));
    Check(device.DrawIndexed(vertices,indices,b.topology));
    Check(device.DrawSlotE8(b.topology,b.vertices,b.indices,b.a,b.b,b.c));
    Check(device.DrawSlotE8(b.topology,b.base,b.vertices,b.index,b.indices,b.a,b.b,b.c));
}
static void Transfers(const RECT* a, const RECT* b, bool linear) {
    auto c = device.HeadColor(0);
    auto d = device.HeadColor(1);
    device.CopyTexture(sheets[1],sheets[3],a,b);
    device.CopyTexture(*sheets[3],*sheets[1],a,b);
    device.UpdateTexture(sheets[1],sheets[3]);
    device.Stretch(c,d,a,b,linear);
    device.Stretch(*d,*c,a,b,!linear);
    device.Readback(c,sheets[3]);
    device.Readback(*d,*sheets[1]);
}
static void Counts() {
    for (auto& c : device.mColors) floats::Print(U(c.use_count()));
    for (auto& d : device.mDepths) floats::Print(U(d.use_count()));
    floats::Print(U(device.mDefaultColor.use_count()));
    floats::Print(U(device.mDefaultDepth.use_count()));
    for (U i = 1; i <= 3; ++i) floats::Print(U(sheets[i].use_count()));
    for (U i = 1; i <= 9; ++i) floats::Print(U(resources[i].use_count()));
}
#include "cd3d_script.inc"
int main(int argc,char** argv) { return device_test::Run(argc > 1 ? std::atoi(argv[1]) : 4096); }
