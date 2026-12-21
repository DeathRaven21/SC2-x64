#include "camera.h"
#include "prim_batch.h"
#include "../minimap_fixture.h"
#include <windows.h>

namespace minimap {
using namespace camera32;
using U=unsigned;

// Preserve the DPC viewport walk, clipping and camera math. Intercept the
// external device and shader calls and the separately tested debug layers.
const Scene* data;
struct View {
    U* table;
    const Camera* camera;
    bool mini;
};
U renderer[41],services[14],views[12];
U* rendererObject=renderer;
static U __stdcall Renderer() { return P(&rendererObject); }
static U __stdcall Width(U) { return data->screenX; }
static U __stdcall Height(U) { return data->screenY; }
static U __stdcall None() { return 0; }
static U __stdcall One(U) { return 0; }
static void __stdcall Two(U,U) {}
static void __stdcall Four(U,U,U,U) {}
static void __stdcall Five(U,U,U,U,U) {}
static U __fastcall CameraOf(View* v) { return P(v->camera); }
static U __fastcall Mini(View* v) { return v->mini; }
static U __fastcall Hidden(View*) { return data->hide; }
static U __stdcall Focus() {
    static float pos[3]{};
    pos[1]=data->focus;
    return P(pos);
}
static void __stdcall Submit(prim32::Geometry* b) {
    Trace(b->view,b->projection,b->topology,b->vertices.start,b->vertices.size(),
          b->indices.start,b->indices.size());
    b->Clear();
}
static void __stdcall SelectName(prim32::Geometry*,const char* name) { std::puts(name); }
struct Texture { U color,control; };
static Texture* __cdecl GetSolid(Texture* out,U color) { *out={color,0};return out; }
static void __stdcall UseTexture(Texture* texture) { std::printf("solid %08x\n",texture->color); }

void Draw(const Scene& s,const Camera& inset,const Camera& main) {
    data=&s;
    prim32::Geometry batch;
    batch.Reserve();
    U world[0x1000/4]{},session[0x2000/4]{},view[16]{},terrain[2]{},fx[16]{};
    U heights[3]{0,U(s.width+1),U(s.height+1)};
    U map[6]{P(heights)};
    std::memcpy(map+2,&s.playable,16);
    terrain[1]=P(map);
    view[0x34/4]=P(terrain);
    session[0x34/4]=P(view);
    session[0x4c4/4]=s.observer ? ~0u : 0u;
    *reinterpret_cast<U*>(0x18ca63c)=P(session);
    *reinterpret_cast<unsigned char*>(0x15268bb)=s.fog;
    View viewport[2]{{views,&inset,true},{views,&main,false}};
    U records[6]{P(viewport+1),s.head^U(s.other),0,P(viewport),s.head,0};
    world[0xc74/4]=P(records);
    world[0xc78/4]=P(records+6);
    world[0xc80/4]=P(fx);
    world[0xc88/4]=P(&batch);
    // Original HUD map image callback and world renderer slot +0x214.
    world[0]=0x1395f64;
    *reinterpret_cast<U*>(0x18ca588)=P(world);
    *reinterpret_cast<U*>(0x18f3dac)=0;
    Call(0xbe5050);
    *reinterpret_cast<U*>(0x18f3dac)=P(viewport);
    Call(0xbe5050);
    batch.Cleanup();
}
template<class F> U Fn(F fn) { return reinterpret_cast<U>(fn); }
void Install() {
    *reinterpret_cast<U*>(0x18cebbc)=0x7fc00000; // InvalidVector3f
    *reinterpret_cast<U*>(0x18f9ab8)=0;
    views[0]=Fn(&Four);
    views[4]=Fn(&None);
    views[5]=Fn(&CameraOf);
    views[6]=Fn(&Focus);
    views[10]=Fn(&Hidden);
    views[11]=Fn(&Mini);
    renderer[7]=renderer[38]=renderer[40]=Fn(&One);
    services[1]=Fn(&Renderer);
    services[6]=Fn(&Width);
    services[7]=Fn(&Height);
    services[13]=Fn(&Four);
    *reinterpret_cast<U*>(0x18f9760)=P(services);
    *reinterpret_cast<U*>(0x1937314)=1;
    HookJump(0x43a590,reinterpret_cast<void*>(&SelectName));
    HookJump(0x43c680,reinterpret_cast<void*>(&Submit));
    HookJump(0x44d3d0,reinterpret_cast<void*>(&GetSolid));
    HookJump(0x43a9d0,reinterpret_cast<void*>(&UseTexture));
    HookJump(0x43adb0,reinterpret_cast<void*>(&None));
    HookJump(0xa018e0,reinterpret_cast<void*>(&None));
    HookJump(0xa01800,reinterpret_cast<void*>(&One));
    HookJump(0xa1d430,reinterpret_cast<void*>(&Two));
    HookJump(0x457220,reinterpret_cast<void*>(&Five));
    HookJump(0x457e00,reinterpret_cast<void*>(&None));
    for (U fn:{0x45f760,0x45fa00,0x45f660,0x45f4c0})
        HookJump(fn,reinterpret_cast<void*>(&One));
}
} // namespace minimap
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll ? GetProcAddress(dll,"D3DXMatrixMultiply") : nullptr;
    auto inverse=dll ? GetProcAddress(dll,"D3DXMatrixInverse") : nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    minimap::Install();
    return minimap::Run<camera32::Camera>(argc>1 ? std::atoi(argv[1]) : 512,minimap::Draw);
}
