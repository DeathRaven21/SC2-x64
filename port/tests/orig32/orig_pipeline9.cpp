#include "../pipeline9_fixture.h"
#include "orig32.h"

static U state[4]{},dev[0xe4/4]{0x13a71d4};
static Regs self{0,P(dev)};
static LONG WINAPI Increment(LONG* value) { return InterlockedIncrement(value); }
static LONG WINAPI Decrement(LONG* value) { return InterlockedDecrement(value); }
static void Start() {
    SetImport(0x10c5470,reinterpret_cast<void*>(Increment));
    SetImport(0x10c546c,reinterpret_cast<void*>(Decrement));
    Check(Call(0xba9c30,{},{P(state),P(&driver)})==P(state));
    dev[0x90/4]=P(state);
    manager=reinterpret_cast<Manager*>(state[1]);
}
static void Finish() {
    manager->lpVtbl->AddRef(manager);
    Call(0xba9cc0,{0,P(state)},{0});
    Check(manager->lpVtbl->Release(manager)==0);
}
static void Invalidate() { Call(0xb9d640,self); }
static void Defaults() { Call(0xba9d40,{P(state)}); }
static void ClearTextures() { Call(0xb9d5e0,self); }
static void ClearTexture(U i) { Call(0xb9d610,self,{i}); }
static void SetWireframe(bool on) { Call(0xb9d940,self,{on}); }
static void SetColorWrite(bool rgb,bool a) { Call(0xb9d980,self,{rgb,a}); }
static void SetFog(bool on,const D3DMATRIX* m,float x,float y,U c) {
    Call(0xb9d900,self,{on,P(m),floats::Bits(x),floats::Bits(y),c});
}
static void SetClipPlane(U i,bool on,const D3DXVECTOR3* a,const D3DXVECTOR3* b,const D3DXMATRIX* m) {
    Call(0xb9d9e0,self,{i,on,P(a),P(b),P(m)});
}
static void Technique() { Call(0xb9dae0,self); Call(0xb9db00,self); }
#include "../pipeline9_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dll) return 3;
    for (auto import: {0x10c5a10,0x10c5a14,0x10c5a28,0x10c5a44,0x10c5a78}) {
        auto name=import==0x10c5a10 ? "D3DXPlaneTransform" : import==0x10c5a14 ? "D3DXMatrixTranspose"
                 :import==0x10c5a28 ? "D3DXPlaneFromPointNormal" : import==0x10c5a44 ? "D3DXPlaneNormalize"
                 : "D3DXMatrixInverse";
        auto symbol=GetProcAddress(dll,name);
        if (!symbol) return 3;
        SetImport(import,reinterpret_cast<void*>(symbol));
    }
    int result=Run(argc>1 ? std::atoi(argv[1]) : 100);
    FreeLibrary(dll);
    return result;
}
