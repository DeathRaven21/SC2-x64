#include "camera.h"
#include <windows.h>
#include "../shadowcamera_fixture.h"

namespace camera_case {
using namespace camera32;
U& Word(U p) { return *reinterpret_cast<U*>(p); }
float& Float(U p) { return *reinterpret_cast<float*>(p); }
extern "C" U __fastcall Query(const Frustum* planes,U,U,U flags,U,U,U out) asm("_ShadowQuery");
__attribute__((naked)) void QueryBridge() {
    asm volatile("mov %edi,%ecx; jmp _ShadowQuery");
}

struct Original {
    static inline const Sample* sample;
    static inline U submitted=0,singular=0;
    using Inverse=Matrix4* (__stdcall*)(Matrix4*,float*,const Matrix4*);
    static inline Inverse inverse;
    static Matrix4* __stdcall ObserveInverse(Matrix4* out,float* determinant,const Matrix4* in) {
        auto* result=inverse(out,determinant,in);
        if (!result) ++singular;
        return result;
    }
    static inline Camera* camera;
    static inline U provider[1]{},vtable[24]{},list[32][128]{};
    static inline U renderer[1],calls[44],cleared=0;
    static void __thiscall Unbind(U) {}
    static void __thiscall Bind(U,U) {}
    static void __thiscall Clear(U,U color,U depth,U stencil,U rgba,float z,U value) {
        if (color!=U(!sample->hardware) || !depth || stencil!=sample->stencil ||
            rgba!=~0u || z!=1 || value!=0) std::abort();
        ++cleared;
    }
    static U __thiscall View(U) { return P(camera); }
    static float __thiscall Range(U) { return sample->distance; }
    static float __thiscall Maximum(U,U,U) { return sample->maximum; }
    static U __cdecl Models() { return P(list); }
    static void __stdcall Empty(U) {}
    static void __stdcall Two(U,U) {}
    static void __thiscall Submit(U items,U,U,U pass,U) {
        if (pass!=1) std::abort();
        for (U p=Word(items);p<Word(items+4);p+=4) {
            ++submitted;
            Print((Word(p)-P(list))/U(sizeof(list[0])));
        }
    }
    Original() {
        Float(0x15a050c)=1.f;
        Call(0x108a0a0);
        Call(0x108a080);
        if (Word(0x18ed4d8)!=0x7f800000u || Word(0x18ed4dc)!=0xff800000u) std::abort();
        Word(0x18ca55c)=0;
        Word(0x18f3238)=P(renderer);
        *renderer=P(calls);
        calls[40]=P((void*)Bind);
        calls[42]=P((void*)Clear);
        calls[43]=P((void*)Unbind);
        HookJump(0x9e21a0,(void*)Two);
        provider[0]=P(vtable);
        vtable[2]=P((void*)View);
        vtable[20]=P((void*)Range);
        vtable[21]=P((void*)Maximum);
        HookJump(0x9e2b20,(void*)Models);
        HookJump(0x534fe0,(void*)QueryBridge);
        HookJump(0x9e1d60,(void*)Submit);
        HookJump(0x45fa00,(void*)Empty);
        HookJump(0x45f800,(void*)Empty);
        HookJump(0x45f8a0,(void*)Two);
    }
    void Apply(const Sample& test) {
        Camera local;
        camera=&local;
        Configure(local,test);
        sample=&test;
        U state[100]{};
        auto base=P(state);
        state[1]=Word(0x1527800)=test.fidelity;
        *(unsigned char*)(base+9)=test.stencil;
        *(unsigned char*)(base+10)=test.hardware;
        Float(0x152686c)=test.fit;
        Word(0x18ca5b4)=test.overrideDepth;
        Float(0x18ca5b8)=test.span;
        Word(base+0x14)=512<<test.fidelity;
        Float(base+0x18)=100+50*test.fidelity;
        Float(base+0x1c)=test.fidelity==4 ? 700 : 450+50*test.fidelity;
        constexpr float bias[]={.1f,.085f,.07f,.055f},slope[]={.28f,.22f,.16f,.16f};
        Float(base+0x20)=bias[test.fidelity-1];
        Float(base+0x24)=slope[test.fidelity-1];
        *reinterpret_cast<unsigned char*>(0x1526870)=test.clip;
        cleared=submitted=singular=0;
        bool result=Call(0xa0d150,{0,P(&test.sun)},{base,P(provider),Bits(test.depth)})&255;
        if (cleared!=U(!result)) std::abort();
        Print(U(result));
        // A failed slice inverse followed by the two failed warp inverses
        // leaves stack-dependent matrices. The submission is still valid.
        if (result && !submitted && singular==3) {
            std::printf("singular ");
            return;
        }
        for (U offset:{0x68,0xa8,0xe8,0x128})
            Print(*reinterpret_cast<Matrix4*>(base+offset));
    }
};

extern "C" U __fastcall Query(const Frustum* planes,U,U,U flags,U,U,U out) {
    if (flags!=0xf00) std::abort();
    Print(planes->planes.size());
    for (U i=0;i<planes->planes.size();++i) Print(planes->planes[i]);
    auto& t=*Original::sample;
    U* dest=reinterpret_cast<U*>(Word(out));
    for (U i=0;i<t.items.size();++i) {
        const auto& o=t.items[i];
        U p=dest[i]=P(Original::list[i]);
        Word(p+0x30)=1;
        std::memcpy(reinterpret_cast<void*>(p+0xe8),&o.center,12);
        Float(p+0xf4)=o.radius;
        std::memcpy(reinterpret_cast<void*>(p+0x114),&o.center,60);
    }
    Word(out+4)=P(dest+t.items.size());
    return U(t.items.size());
}
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dll) return 3;
    for (auto [slot,name]:{std::pair<unsigned,const char*>{0x10c5a64,"D3DXMatrixMultiply"},
                           {0x10c5a6c,"D3DXMatrixLookAtRH"},{0x10c5a78,"D3DXMatrixInverse"}}) {
        auto fn=GetProcAddress(dll,name);
        if (!fn) return 4;
        if (slot==0x10c5a78) {
            using Source=camera_case::Original;
            Source::inverse=reinterpret_cast<Source::Inverse>(fn);
            SetImport(slot,reinterpret_cast<void*>(Source::ObserveInverse));
        } else SetImport(slot,reinterpret_cast<void*>(fn));
    }
    int result=camera_case::Exercise<camera_case::Original>(argc>1 ? std::atoi(argv[1]) : 256);
    FreeLibrary(dll);
    return result;
}
