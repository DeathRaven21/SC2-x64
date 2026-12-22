#include "bvser.h"
#include "frustum.h"
#include "prim_batch.h"
#include "../resicons_fixture.h"

namespace resicons {
using bvser32::Word;
static void TestBuffers() {
    // The original MSVC unwind handlers call these three destructors. The
    // inline data stores its original capacity pointer after a spill.
    U storage[4+0x500/4]{};
    U p=P(storage),start=p+16;
    auto probe=[&](U init,U release,U bytes,U stride) {
        Call(init,{p,start});
        if (storage[0]!=start || storage[1]!=start || storage[2]!=start+bytes ||
            storage[3]!=start) std::abort();
        storage[1]+=stride;
        Call(release,{0,0,0,0,p});
        if (storage[1]!=start) std::abort();
        storage[4]=storage[2];
        storage[0]=Call(0xefe00e,{},{bytes*2});
        storage[1]=storage[0]+bytes+stride;
        storage[2]=storage[0]+bytes*2;
        if (stride==20) for (U j=0;j<=64;++j)
            if (Call(0xa676f0,{j,p})!=storage[0]+stride*j) std::abort();
        Call(release,{0,0,0,0,p});
        if (storage[0]!=start || storage[1]!=start || storage[2]!=start+bytes) std::abort();
    };
    probe(0xa67600,0xa67620,0x200,8);
    probe(0xa67650,0xa67670,0x80,8);
    probe(0xa676a0,0xa676c0,0x500,20);
    probe(0xa67700,0xa67720,0x500,20);
    probe(0xa67700,0xa67750,0x500,20);
}
static const Sample* current;
static U images[2][8];
static unsigned indexImage;
static void __stdcall Technique(U,const char* name) { std::printf("%s ",name); }
static U __cdecl Texture(U out,const char* name,U border) {
    if (indexImage>=2) std::abort();
    auto* image=images[indexImage++];
    Word(out)=current->Load(name,border,image[3],image[4])?P(image):0;
    Word(out+4)=0;
    return out;
}
static void __stdcall Bind(U* texture) {
    Print(Word(*texture+12));Print(Word(*texture+16));
}
static std::uint64_t __cdecl Timer() { return 80ull+current->time; }
static void __stdcall SetTime(float value) { Print(value); }
static void __stdcall Flush(prim32::Geometry* batch) {
    if (current->fullCoverage && batch->vertices.size()!=current->count*4) std::abort();
    if (batch->vertices.size()) batch->Trace();
    batch->Clear();
}

void Original(const Field& field,const Sample& s) {
    current=&s;
    indexImage=0;
    U view[0x500/4]{},outer[16]{},inner[2]{},resources[5]{};
    struct Map { U samples,pad;gpg::Rect2i area; } map;
    struct Samples { const std::uint16_t* values;int width,height; } samples{field.heights,edge,edge};
    view[0x34/4]=P(outer);
    outer[0x34/4]=P(inner);
    inner[1]=P(&map);
    map.samples=P(&samples);
    map.area=s.playable;
    Call(0x5e88c0,{},{P(resources)});
    view[0x440/4]=P(resources);
    for (U i=0;i<s.count;++i)
        Call(bvser32::Slot(P(resources),1),{0,P(resources)},{U(s.items[i].type),P(&s.items[i].bounds)});
    struct Camera {
        U data[0x360/4]{};
        planes32::Frustum world;
        U other[0x80/4]{};
    } camera;
    U addr=P(&camera);
    std::memcpy(reinterpret_cast<void*>(addr+0x9c),&s.vp,sizeof s.vp);
    std::memcpy(reinterpret_cast<void*>(addr+0x534),&s.lod,sizeof s.lod);
    Word(addr+0x55c)=Bits(s.w);
    Word(addr+0x560)=Bits(s.h);
    camera.world.planes.InsertRange(camera.world.planes.mStart,s.planes,s.planes+6);
    camera.world.Rebuild();

    *reinterpret_cast<unsigned char*>(0x15205b7)=s.enabled;
    Word(0x1526660)=Bits(s.distance);
    Word(0x1526664)=Bits(s.scale);
    prim32::Geometry batch;
    batch.Reserve();
    Call(0xa66b10,{0,P(&batch),P(view)},{addr});
    batch.Cleanup();
    Call(0x5e8900,{0,P(resources)});
}
} // namespace resicons

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace resicons;
    bvser32::Redirect();
    TestBuffers();
    Call(0x10671c0); // EmptyBox starts each axis at positive and negative infinity.
    HookJump(0x43a590,reinterpret_cast<void*>(Technique));
    HookJump(0x44e090,reinterpret_cast<void*>(Texture));
    HookJump(0x43a9d0,reinterpret_cast<void*>(Bind));
    HookJump(0x43c680,reinterpret_cast<void*>(Flush));
    HookJump(0xb81330,reinterpret_cast<void*>(Timer));
    HookJump(0x45f4c0,reinterpret_cast<void*>(SetTime));
    Word(0x18f9c50)=1;
    Word(0x18f9c48)=80;
    Word(0x18ca790)=1024;
    Word(0x18ca78c)=Bits(1.f/1024);
    return Run(argc,argv,Original);
}
