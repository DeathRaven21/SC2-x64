#include "debug_draw.h"
#include "prim_batch.h"
#include "../debugrender_fixture.h"

namespace debugdraw {
struct Face { U vtable,refs; int height; };
static Face faces[3]{{0,1,12},{0,1,13},{0,1,14}};
static void __stdcall Submit(prim32::Geometry* batch) {
    if (batch->vertices.size()) batch->Trace();
    batch->Clear();
}
static void __stdcall SelectName(prim32::Geometry*,const char* name) { Select(name); }
struct Texture { U color,control; };
static Texture* __cdecl GetSolid(Texture* out,U color) {
    *out={color,0};
    return out;
}
static void __stdcall UseTexture(Texture* texture) { Solid(texture->color); }

extern "C" __attribute__((used)) Face** __cdecl GetDebugFace(int height,Face** out,const char* name) {
    Font(height,name);
    if (height<12 || height>14) std::abort();
    *out=faces+(height-12);
    ++(*out)->refs;
    return out;
}
static __attribute__((naked)) void GetFace() {
    asm volatile("pushl 8(%esp); pushl 8(%esp); pushl %ecx; call _GetDebugFace; addl $12,%esp; ret");
}

struct TextArgs { Face* face; const char* text; U geometry; Vec *x,*y; U color; float limit; };
extern "C" __attribute__((used)) void __cdecl DrawDebugText(const Vec* origin,TextArgs* args) {
    Text(args->face->height,args->text,*origin,*args->x,*args->y,args->color,args->limit);
}
static __attribute__((naked)) void DrawFace() {
    asm volatile("leal 4(%esp),%edx; pushl %edx; pushl %eax; call _DrawDebugText; addl $8,%esp; ret $28");
}

void Render(const Scene& s) {
    struct Camera { U pad[7]; Matrix projection,view,combined; } camera{{},s.projection,s.view,s.combined};
    Queue q{};
    Segment lines[4]{};
    Label labels[4]{};
    World world[4]{};
    Screen screen[4]{};
    Quad quads[4]{};
    q.lines={0,lines,lines+s.lines,lines+4};
    q.labels={0,labels,labels+s.labels,labels+4};
    q.world={0,world,world+s.world,world+4};
    q.screen={0,screen,screen+s.screen,screen+4};
    q.quads={0,quads,quads+s.quads,quads+4};
    for (unsigned i=0;i<4;++i) {
        lines[i]={s.v[i],s.v[(i+1)%4],s.colors[i],s.colors[(i+1)%4]};
        labels[i]={s.v[i],{},s.fonts[i],s.colors[i]};
        world[i]={s.v[i],s.v[1],s.v[2],{},s.fonts[i],s.colors[i]};
        screen[i]={{s.v[i].x,s.v[i].y},{},s.fonts[i],s.colors[i]};
        quads[i]={{s.v[0],s.v[1],s.v[2],s.v[3]},s.colors[i]};
        stats32::Init(labels[i].text,s.text[i]);
        stats32::Init(world[i].text,s.text[i]);
        stats32::Init(screen[i].text,s.text[i]);
    }
    prim32::Geometry batch;
    batch.Reserve();
    Call(0x457220,{},{P(&q),P(&batch),P(&camera),U(s.width),U(s.height)});
    floats::Print(batch.view);
    floats::Print(batch.projection);
    std::puts("");
    batch.Cleanup();
    for (auto& face:faces) if (face.refs!=1) std::abort();
    for (unsigned i=0;i<4;++i) {
        stats32::Take(labels[i].text);
        stats32::Take(world[i].text);
        stats32::Take(screen[i].text);
    }
}
} // namespace debugdraw

int main(int argc,char** argv) {
    using namespace debugdraw;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0x43a590,reinterpret_cast<void*>(&SelectName));
    HookJump(0x43c680,reinterpret_cast<void*>(&Submit));
    HookJump(0x44d3d0,reinterpret_cast<void*>(&GetSolid));
    HookJump(0x43a9d0,reinterpret_cast<void*>(&UseTexture));
    HookJump(0x429430,reinterpret_cast<void*>(&GetFace));
    HookJump(0x42a4b0,reinterpret_cast<void*>(&DrawFace));
    Call(0x1063fb0);
    Call(0x10638a0);
    return Scenes(argc,argv);
}
