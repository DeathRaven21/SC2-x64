#pragma once
#define CINTERFACE
#include "../include/gpg/PipelineState.h"
#include "float_fixture.h"
#include <d3dx9effect.h>
#include <initializer_list>
using namespace gpg::gal;
using U = uint32_t;
using Dev = IDirect3DDevice9;
using Manager = ID3DXEffectStateManager;

static IDirect3DDevice9Vtbl table{};
static Dev driver{&table};
static IDirect3DVertexShader9 vertex[2]{};
static IDirect3DPixelShader9 pixel[2]{};
static IDirect3DBaseTexture9 texture{};
static Manager* manager;
static DWORD errors;
static void Check(bool v) { if (!v) std::abort(); }
static HRESULT Log(Dev* d,char op,U x,U y=0,U z=0) {
    Check(d==&driver);
    std::printf("%c%x,%x,%x ",op,x,y,z);
    return ((x+y+z)&errors)==1 ? E_FAIL : S_OK;
}
static HRESULT STDMETHODCALLTYPE Render(Dev* d,D3DRENDERSTATETYPE state,DWORD v) { return Log(d,'R',state,v); }
static HRESULT STDMETHODCALLTYPE Sample(Dev* d,DWORD i,D3DSAMPLERSTATETYPE t,DWORD v) { return Log(d,'S',i,t,v); }
static HRESULT STDMETHODCALLTYPE Stage(Dev* d,DWORD i,D3DTEXTURESTAGESTATETYPE t,DWORD v) { return Log(d,'T',i,t,v); }
static HRESULT STDMETHODCALLTYPE Tex(Dev* d,DWORD i,IDirect3DBaseTexture9* t) {
    Check(!t||t==&texture);
    return Log(d,'B',i,bool(t));
}
static HRESULT STDMETHODCALLTYPE VS(Dev* d,IDirect3DVertexShader9* s) { return Log(d,'V',s ? U(s-vertex+1) : 0); }
static HRESULT STDMETHODCALLTYPE PS(Dev* d,IDirect3DPixelShader9* s) { return Log(d,'P',s ? U(s-pixel+1) : 0); }
static HRESULT STDMETHODCALLTYPE FVF(Dev* d,DWORD v) { return Log(d,'F',v); }
static HRESULT STDMETHODCALLTYPE Light(Dev* d,DWORD i,const D3DLIGHT9* l) { return Log(d,'L',i,l->Type); }
static HRESULT STDMETHODCALLTYPE Enable(Dev* d,DWORD i,BOOL b) { return Log(d,'E',i,b); }
static HRESULT STDMETHODCALLTYPE Material(Dev* d,const D3DMATERIAL9* m) { return Log(d,'M',floats::Bits(m->Power)); }
static HRESULT STDMETHODCALLTYPE Patch(Dev* d,float n) { return Log(d,'N',floats::Bits(n)); }
static HRESULT STDMETHODCALLTYPE Transform(Dev* d,D3DTRANSFORMSTATETYPE t,const D3DMATRIX* m) {
    floats::Print(*m);
    return Log(d,'X',t);
}
static HRESULT STDMETHODCALLTYPE Plane(Dev* d,DWORD i,const float* f) {
    for (int k=0;k<4;++k) floats::Print(f[k]);
    return Log(d,'C',i);
}
template<char Op,class T>
static HRESULT STDMETHODCALLTYPE Constant(Dev* d,UINT i,const T* data,UINT n) {
    U word;
    std::memcpy(&word,data,sizeof word);
    return Log(d,Op,i,n,word);
}
static void Setup() {
    table.SetRenderState=Render; table.SetSamplerState=Sample; table.SetTextureStageState=Stage;
    table.SetTexture=Tex; table.SetVertexShader=VS; table.SetPixelShader=PS; table.SetFVF=FVF;
    table.SetLight=Light; table.LightEnable=Enable; table.SetMaterial=Material;
    table.SetNPatchMode=Patch; table.SetTransform=Transform; table.SetClipPlane=Plane;
    table.SetVertexShaderConstantF=Constant<'a',float>; table.SetVertexShaderConstantI=Constant<'b',int>;
    table.SetVertexShaderConstantB=Constant<'c',BOOL>; table.SetPixelShaderConstantF=Constant<'d',float>;
    table.SetPixelShaderConstantI=Constant<'e',int>; table.SetPixelShaderConstantB=Constant<'f',BOOL>;
}
static void Interface() {
    auto& v=*manager->lpVtbl;
    GUID unknown={0,0,0,{0xc0,0,0,0,0,0,0,0x46}};
    GUID state={0x79aab587,0x6dbc,0x4fa7,{0x82,0xde,0x37,0xfa,0x17,0x81,0xc5,0xce}};
    GUID wrong=state; wrong.Data4[7]^=0x80;
    for (auto& id:{unknown,state,wrong}) {
        void* p=manager;
        auto hr=v.QueryInterface(manager,id,&p);
        if (FAILED(hr)) Check(!p && hr==E_NOINTERFACE);
        else Check(p==manager);
        std::printf("I%x,%u ",U(hr),p ? U(v.Release(manager)) : 0u);
    }
    Check(v.AddRef(manager)==2 && v.Release(manager)==1);
}

static void Apply(U key) {
    auto& v=*manager->lpVtbl;
    U value=key>>4, i=key%21;
    auto sampler=D3DSAMPLERSTATETYPE(key%13+1);
    auto stage=D3DTEXTURESTAGESTATETYPE(1+key%28);
    auto render=D3DRENDERSTATETYPE(7+key%200);
    for (int j=0; j<2; ++j) {
        HRESULT h[]{
            v.SetRenderState(manager,render,value),
            v.SetSamplerState(manager,i,sampler,value),
            v.SetTextureStageState(manager,i,stage,value),
            v.SetTexture(manager,i,(key&8)?&texture:nullptr),
            v.SetFVF(manager,value&3),
            v.SetVertexShader(manager,(key&1) ? vertex+(i&1) : nullptr),
            v.SetPixelShader(manager,(key&2) ? pixel+(i&1) : nullptr)
        };
        floats::Print(h);
    }
    float data[4]{floats::FromBits(key)};
    int ints[4]{int(key)}; BOOL bools[]{BOOL(key)};
    D3DLIGHT9 light{}; light.Type=D3DLIGHTTYPE(1+i%3);
    D3DMATERIAL9 mat{}; mat.Power=float(value);
    HRESULT h[]{
        v.SetLight(manager,i,&light),v.LightEnable(manager,i,key&1),
        v.SetMaterial(manager,&mat),v.SetNPatchMode(manager,data[0]),
        v.SetVertexShaderConstantF(manager,i,data,1),v.SetVertexShaderConstantI(manager,i,ints,1),
        v.SetVertexShaderConstantB(manager,i,bools,1),v.SetPixelShaderConstantF(manager,i,data,1),
        v.SetPixelShaderConstantI(manager,i,ints,1),v.SetPixelShaderConstantB(manager,i,bools,1)
    };
    floats::Print(h);
}
