#include "bvser.h"
#include "frustum.h"
#include "spatialtree.h"
#include "../indicatorwires_fixture.h"
#include <cstddef>

namespace debugwire {
using bvser32::Word;
static U scene,projection,units;
static U __thiscall Camera(U) { return projection; }
static U __thiscall Units(U) { return units; }
static U __cdecl Renderer() { return scene; }
static void __stdcall Technique(U,const char* name) { output.Select(name); }
static U __cdecl Solid(U result,U color) {
    output.Solid(color);
    Word(result)=123;
    Word(result+4)=0;
    return result;
}
static void __stdcall Bind(U ref) { Check(Word(ref)==123); }
static void __stdcall Flush(U batch) {
    Check((Word(batch+0x14c)&255)==1);
    output.Flush(reinterpret_cast<void*>(batch+0x8c),reinterpret_cast<void*>(batch+0xcc));
    Word(batch+0x14c)=0;
}
extern "C" void __fastcall WireBox(U color,const Box* b) asm("_DebugWireBox");
extern "C" void __fastcall WireBox(U color,const Box* b) { output.Box(b,color); }
__attribute__((naked)) void BoxCall() { asm volatile("mov %eax,%edx; jmp _DebugWireBox"); }
static void __cdecl Sphere(U,float radius) {
    const gpg::Vector3* p;
    asm volatile("":"=D"(p));
    output.Sphere(*p,radius);
}
extern "C" void __fastcall Volume(U model,Box* out) asm("_DebugWireVolume");
extern "C" void __fastcall Volume(U model,Box* out) {
    std::memcpy(out,reinterpret_cast<void*>(model+0x114),sizeof *out);
}
__attribute__((naked)) void VolumeCall() {
    asm volatile("mov %eax,%ecx; mov %edi,%edx; jmp _DebugWireVolume");
}

struct Original {
    struct Render { U prefix[0xfc/4]{};tree::Original models; } render;
    struct Player { U prefix[0x68/4]{};tree::Original records; } player;
    struct View {
        U prefix[0x1c/4]{};
        gpg::Matrix4 projection,view;
        U pad[(0x360-0x9c)/4]{};
        planes32::Frustum world;
        float lod;
        gpg::Vector4 width,scaled,pixel;
    } view;
    static_assert(offsetof(View,pixel)==0x544);
    U actors[32][0x174/4]{},table[45]{},camera=P(table),batch[0x154/4]{};
    U entity[0x1c4/4]{},mesh[0x40/4]{},renderer[0xb0/4]{},lod[0x30/4]{},level=P(lod),scm[0x54/4]{};
    U refs[8]{},visible[4]{P(refs),P(refs+8),P(refs+8),P(refs)};

    explicit Original(const Test& t) {
        scene=P(&render);
        projection=P(&view);
        units=P(visible);
        table[2]=P(reinterpret_cast<void*>(Camera));
        table[44]=P(reinterpret_cast<void*>(Units));
        view.projection=t.projection;
        view.view=t.view;
        view.pixel=t.pixel;
        auto& planes=view.world.planes;
        planes.InsertRange(planes.mStart,t.planes,t.planes+t.planeCount);
        view.world.Rebuild();
        render.models.Resize(128,128);
        player.records.Resize(128,128);
        for (U i=0;i<t.modelCount;++i) {
            auto* p=actors[i];
            std::memcpy(p+0x114/4,&t.actors[i].box,60);
            std::memcpy(p+0xe8/4,&t.actors[i].box.center,12);
            p[0xf4/4]=Bits(t.actors[i].radius);
            Call(0x532830,{0x800,P(p),0,0,P(render.models.slots[i])},{P(render.models.db),P(t.bounds+i)});
            if (i&1) Call(0x532830,{0x100,P(p),0,0,P(player.records.slots[i])},
                         {P(player.records.db),P(t.bounds+i)});
        }
        const auto& u=t.unit;
        if (u.mode) entity[0x2c/4]=P(renderer);
        renderer[0x20/4]=P(mesh);
        mesh[0x30/4]=P(&level);
        mesh[0x34/4]=P(&level)+(u.mode>1?4:0);
        if (u.mode>2) lod[0x24/4]=P(scm);
        std::memcpy(scm+0x34/4,&u.mesh,24);
        std::memcpy(renderer+0x38/4,&u.scale,12);
        std::memcpy(entity+0x70/4,&u.current,28);
        std::memcpy(entity+0x8c/4,&u.previous,28);
        entity[0xa8/4]=Bits(u.rate);
        entity[0x1a0/4]=Bits(-1.f);
        refs[2]=P(entity)+8;
        refs[4]=8;
        if (t.occupied) refs[6]=refs[2];
    }

    void Storage(const Test& t) {
        U pointers[4+20]{},boxes[4+120]{};
        Call(0xa09830,{P(pointers)});
        Call(0xa098a0,{P(boxes)});
        Call(0x534de0,{P(pointers)},{P(render.models.db),0xf00});
        Call(0x5351e0,{0,0,0,0,P(boxes)},{P(player.records.db)});
        auto inspect=[&](U* data,U size,U start,U finish,U reset) {
            Check(Call(start,{P(data)})==data[0] && Call(finish,{P(data)})==data[1]);
            output.hash.Add((data[1]-data[0])/size);
            output.hash.Add(data[0]==data[3]);
            Call(reset,{0,0,0,0,P(data)});
            Check(data[0]==data[1] && data[1]==data[3] && data[2]-data[0]==20*size);
        };
        inspect(pointers,4,0xa09810,0xa09820,0xa09850);
        inspect(boxes,24,0xa09880,0xa09890,0xa098c0);
        // The second group of inlined range accessors has a caller-supplied buffer.
        U external[4]{};
        Call(0xa099e0,{P(external),P(boxes+4)});
        Check(external[2]==P(boxes+124));
        Call(0x5351e0,{0,0,0,0,P(external)},{P(render.models.db)});
        inspect(external,24,0xa098f0,0xa09900,(t.flags&1)?0xa09a00:0xa09a60);
    }
    void Draw(const Test& t) {
        Storage(t);
        constexpr U flags[]={0x18ca5b6,0x18ca5b7,0x18ca5c8,0x18ca5c9,0x18ca5ca};
        for (U i=0;i<5;++i) *reinterpret_cast<unsigned char*>(flags[i])=(t.flags>>i)&1;
        Call(0xa08d20,{0,0,0,0,P(batch),P(&camera)},{Bits(t.unit.fraction)});
        Call(0xa092d0,{0,0,0,0,P(batch),P(&camera)},{P(&player)});
    }
};

static void Setup() {
    bvser32::Redirect();
    Call(0x10671e0);
    Call(0x10647a0);
    HookJump(0x9e2b20,reinterpret_cast<void*>(Renderer));
    HookJump(0x9e1340,reinterpret_cast<void*>(VolumeCall));
    HookJump(0x43a590,reinterpret_cast<void*>(Technique));
    HookJump(0x44d3d0,reinterpret_cast<void*>(Solid));
    HookJump(0x43a9d0,reinterpret_cast<void*>(Bind));
    HookJump(0x43c680,reinterpret_cast<void*>(Flush));
    HookJump(0x45a620,reinterpret_cast<void*>(BoxCall));
    HookJump(0x459fa0,reinterpret_cast<void*>(Sphere));
}
} // namespace debugwire
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    debugwire::Setup();
    return debugwire::Run<debugwire::Original>(argc,argv);
}
