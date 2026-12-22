#include "bdf.h"
#include <cstddef>
#include "camera.h"
#include <windows.h>
#include "terrain_surface.h"

namespace terraingpu {
struct Control { U table,strong,weak; };
struct Ref { void* ptr; Control* control; };
static U table[57],*device=table,buffer[4],control[3],stride=44;
struct Token { U* methods; U kind,unused; U* strides; Control ref; };
static Token slots[6]{};
static void __thiscall Dispose(Control* c) {
    auto* t=reinterpret_cast<Token*>(P(c)-offsetof(Token,ref));
    Check(c->strong==0 && c->weak==1);
    Drop(t->kind);
}
static void __thiscall Destroy(Control* c) { Check(!c->strong && !c->weak); }
static Ref* Create(Ref* out,U kind) {
    Check(kind<6 && !slots[kind].ref.weak);
    auto& t=slots[kind];
    t={buffer,kind,0,&stride,{P(control),1,1}};
    *out={&t,&t.ref};
    return out;
}
static Ref* __thiscall Format(U** p,Ref* out,U type) {
    Check(p==&device && type==Layout);
    events.push_back(type);
    return Create(out,type);
}
static Ref* __thiscall Vertex(U** p,Ref* out,U* c) {
    Check(p==&device && c[1]==1 && c[2]==1 && !(c[5]&255));
    InitBuffer(VB,c[3],c[4]);
    return Create(out,VB);
}
static Ref* __thiscall Index(U** p,Ref* out,U* c) {
    Check(p==&device && c[1]==2 && c[3]==1 && !(c[4]&255));
    InitBuffer(IB,c[2],4);
    return Create(out,IB);
}
static void* __thiscall Map(Token* t,U offset,U size,U flags) {
    return Lock(t->kind,offset,size,flags);
}
static void __thiscall Unmap(Token* t) { Unlock(t->kind); }
static void __stdcall Apply(U library,int id) {
    Check(library==P(&shaders)); calls.insert(calls.end(),{14,U(id)});
}
static void __stdcall SetSampler(U stage,const U* s) { Sampler(stage,U(s-samplers)); }
static void __stdcall Projection(const gpg::Matrix4* m) { Constant(10,m,16); }
static void __stdcall LightPosition(const void* v) { Constant(12,v,4); }
static void __stdcall LightRamp(const void* v,U n) { Check(n==1);Constant(13,v,4); }
extern "C" void __cdecl TerrainScroll(const void* v) { Constant(11,v,2); }
__attribute__((naked)) static void Scroll() {
    __asm__("pushl %eax; call _TerrainScroll; addl $4, %esp; retl $4");
}
static void __thiscall SetTexture(Sheet* s,U stage) { Bound(s->id,stage); }
static void __thiscall Clear(void*,U stage) { Bound(0,stage); }
static void Consumed(Ref ref,U kind) {
    Check(ref.ptr==slots+kind && ref.control->strong==2);
    --ref.control->strong;
}
static void __thiscall Indices(void*,Ref ref) { Consumed(ref,IB);calls.push_back(15); }
static void __thiscall Vertices(void*,U stream,Ref ref,U freq,U start) {
    Check(!stream && freq==1 && !start);
    Consumed(ref,VB);calls.push_back(16);
}
static U __thiscall LayoutType(void*,Ref ref) {
    Consumed(ref,Layout);calls.push_back(17);return 1;
}
static void __thiscall DrawIndexed(void*,U* c) {
    Check(c[0]==0x13a6cc4);
    Draw(c[1],c[2],c[3],c[4],c[5],c[6]);
}
static void InstallDraws() {
    HookJump(0x4612a0,reinterpret_cast<void*>(Apply));
    HookJump(0x4613e0,reinterpret_cast<void*>(SetSampler));
    HookJump(0x45fa00,reinterpret_cast<void*>(Projection));
    HookJump(0x45f570,reinterpret_cast<void*>(Scroll));
    HookJump(0x45f760,reinterpret_cast<void*>(LightPosition));
    HookJump(0x45f8a0,reinterpret_cast<void*>(LightRamp));
    sheet[2]=sheet[6]=Address(SetTexture);
    table[44]=Address(Clear);
    table[46]=Address(LayoutType);
    table[47]=Address(Vertices);
    table[48]=Address(Indices);
    table[56]=Address(DrawIndexed);
}
struct Scene {
    U* instance;
    static constexpr U tree=0x18ed408;
    void AddLights() {
        for (U i=0;i<2;++i) Call(0x5376c0,{0,0,0,0,0,P(&boxes[i])},{tree,P(&lights[i])});
    }
    ~Scene() { Call(0x537930,{0,0,0,0,0,tree}); }
    bool Cull(const camera32::Camera& camera,Vector3 center,U view,bool& reflect) {
        return Call(0xa13560,{0,P(instance)},{P(&camera),P(&center),view,P(&reflect)})&255;
    }
    void Render(const camera32::Camera& camera,U view,U phase,bool water,bool blend,U mask) {
        Sheet targets[8]{};
        Shared refs[8]{};
        for (U i=0;i<8;++i) {
            targets[i]={sheet,1000+i};
            if (Has(mask,i)) refs[i].sheet=&targets[i];
        }
        U shadow[96]{};
        reinterpret_cast<unsigned char*>(shadow)[10]=Has(mask,7);
        shadow[0x16c/4]=P(targets+2);
        shadow[0x174/4]=P(targets+7);
        *reinterpret_cast<unsigned char*>(0x15268b5)=serial%5!=0;
        U shadowMap=Has(mask,2)?P(shadow):0;
        switch (phase) {
        case 6: Call(0xa13760,{},{P(instance),P(&camera),view,U(water),
                    U(Has(mask,0)),U(Has(mask,1)),P(refs+4)});break;
        case 7: Call(0xa137e0,{0,P(refs),0,0,P(refs+1)},
                    {P(instance),P(&camera),view,shadowMap,P(refs+4)});break;
        case 8: Call(0xa13860,{},{P(instance),P(&camera),view});break;
        case 9: Call(0xa138c0,{0,P(refs+6),P(refs+5)},
                    {P(instance),P(&camera),shadowMap,P(refs+3),P(refs+4)});break;
        default: Call(0xa13970,{},{P(instance),P(&camera),view,phase,U(water),U(blend),
                    P(refs),P(refs+1),shadowMap,P(refs+3),P(refs+4),P(refs+5),P(refs+6)});
        }
    }
};
struct Original {
    static void Prepare() {
        Install();
        InstallDraws();
        table[14]=P(reinterpret_cast<void*>(Format));
        table[15]=P(reinterpret_cast<void*>(Vertex));
        table[16]=P(reinterpret_cast<void*>(Index));
        buffer[2]=P(reinterpret_cast<void*>(Map));
        buffer[3]=P(reinterpret_cast<void*>(Unmap));
        control[1]=P(reinterpret_cast<void*>(Dispose));
        control[2]=P(reinterpret_cast<void*>(Destroy));
        *reinterpret_cast<U*>(0x18f3238)=P(&device);
        *reinterpret_cast<unsigned char*>(0x1937314)=1;
    }
    static void Publish(File& file) {
        sheets.clear();
        {
            terrainview::Asset asset(file);
            U* instance=asset.instance;
            Call(0xa13220,{0,0,0,0,P(instance)});
            Check(instance[11]==1 && instance[5] && instance[7] && instance[9]);
            auto* materials=reinterpret_cast<Material*>(instance[2]);
            for (unsigned i=0;i<asset.count;++i) Trace(materials[i]);
            Scene scene{instance};
            Draws<camera32::Camera>(serial,scene);
        }
        for (auto& t:slots) Check(!t.ref.weak);
    }
    static void Ranges(U* words,U n,U first,U last) {
        struct Range { U values[4]; };
        static_assert(sizeof(Range)==16);
        Vector<Range> ranges{};
        Check(Call(0xa1af90,{0,P(&ranges)})==P(&ranges));
        Check(Call(0xa1b120,{n+1,0,0,0,0,P(&ranges)})&255);
        Check(ranges.cap==ranges.begin+n+1 && ranges.begin==ranges.end);
        U dst=P(ranges.begin);
        U out=Call(0xa1b310,{},{P(words),P(words+4*n),dst});
        Check(out==dst+16*n);
        ranges.end=ranges.begin+n;
        Range* pos=nullptr;
        Check(Call(0xa1b0e0,{0,0,0,0,P(&pos),P(&ranges)},
                   {dst+16*first,dst+16*last})==P(&pos));
        Check(pos==ranges.begin+first && ranges.end==ranges.begin+(n-(last-first)));
        Range *it=nullptr,*end=nullptr;
        Call(0xa1afd0,{P(&it),P(&ranges)});
        Call(0xa1afe0,{P(&end),P(&ranges)});
        Check(it==ranges.begin && end==ranges.end);
        while (Call(0xa1b030,{P(&it),0,P(&end)})&255) {
            Print(*it);
            Call(0xa1b020,{P(&it)});
        }
        Call(0xa1aff0,{0,0,0,0,P(&ranges)});
        Check(ranges.end==ranges.begin && ranges.cap==ranges.begin+n+1);
        Call(0xa1b170,{0,0,0,0,P(&ranges)});
        Check(!ranges.begin && !ranges.end && !ranges.cap);

        Vector<U*> lights{0x1234,nullptr,nullptr,nullptr};
        Call(0xa1b040,{P(&lights)});
        Check(lights.proxy==0x1234 && !lights.begin && !lights.end && !lights.cap);
        Check(Call(0xa1b1e0,{0,0,0,0,n+1,P(&lights)})&255);
        Check(lights.begin==lights.end && lights.cap==lights.begin+n+1);
        for (U j=0;j<n;++j) *lights.end++=words+j;
        Print(Call(0xa1b080,{0,P(&lights)})&255);
        auto cur=lights.begin;
        while (Call(0xa1b0b0,{P(&cur),0,P(&lights.end)})&255) {
            Check(Call(0xa1b090,{P(&cur)})==P(cur));
            Print(**cur);
            Call(0xa1b0a0,{P(&cur)});
        }
        Check(Call(0xa1b1d0,{P(&cur),0,P(&lights.end)})&255);
        Call(n%2?0xa1b050:0xa1b230,{0,0,0,0,P(&lights)});
        Check(lights.proxy==0x1234 && !lights.begin && !lights.end && !lights.cap);
        Call(0xa1b050,{0,0,0,0,P(&lights)});
    }
    static void Axis(U value) {
        Vector3 axis{};
        Call(0x9cef50,{P(&value),0,0,0,P(&axis)});
        Print(axis);
        U packed[2]{};
        Call(0xa12c40,{P(&value),0,0,0,0,P(packed)});
        Print(packed);
    }
};
} // namespace terraingpu

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    if (!OrigTlsBlock()) return 4;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    for (unsigned f:{0x1097ec0,0x1098040,0x1098090,0x1098220}) Call(f);
    terraingpu::Original::Prepare();
    int rc=terraingpu::Run<terraingpu::Original>(argc,argv);
    FreeLibrary(dll);
    return rc;
}
