#pragma once
#define CINTERFACE
#include <windows.h>
#include <d3dx9.h>
#include <d3d10.h>
#include "effectctx_fixture.h"

namespace fx {

using U = uint32_t;
static void Check(bool ok) { if (!ok) std::abort(); }

static ID3DXEffectVtbl effectTable9{};
static ID3DXEffect effect9{&effectTable9};
static ID3DXEffectPoolVtbl poolTable{};
static ID3DXEffectPool pool{&poolTable};
static ID3DXEffectStateManager manager{};
static ID3D10EffectVtbl effectTable10{};
static ID3D10Effect effect10{&effectTable10};
static ID3D10EffectTechniqueVtbl techniqueTable{};
static ID3D10EffectTechnique techniques[5];
static ID3D10EffectPassVtbl passTable{};
static ID3D10EffectPass pass{&passTable};
static ID3D10EffectVariableVtbl varTable{};
static ID3D10EffectVariable var{&varTable}, annotation{&varTable};
static ID3D10EffectScalarVariableVtbl scalarTable{};
static ID3D10EffectScalarVariable scalar{&scalarTable};
static ID3D10EffectVectorVariableVtbl vectorTable{};
static ID3D10EffectVectorVariable vec{&vectorTable};
static ID3D10EffectMatrixVariableVtbl matrixTable{};
static ID3D10EffectMatrixVariable matrix{&matrixTable};
static ID3D10EffectShaderResourceVariableVtbl resourceTable{};
static ID3D10EffectShaderResourceVariable resource{&resourceTable};
static ID3D10EffectStringVariableVtbl textTable{};
static ID3D10EffectStringVariable text{&textTable};

static IDirect3DBaseTexture9 tex9{};
static IDirect3DTexture9 render9{};
static IDirect3DCubeTexture9 cube9{};
#ifdef _WIN64
#define FX_CALL
static ID3D10Texture2D tex10{};
#else
#define FX_CALL __attribute__((stdcall))
#endif
static ID3D10ShaderResourceView texView{}, targetView{};

static const char* names[]{"First","Long technique name for SSO","Three","","Last"};
static const char key[] = "parameter", annot[] = "annotation";
static char payload[50]{};
static float values[80];
static U trial, count, refs, mode, index, bytes;
static int number;
static float value;
static BOOL boolean;
static HRESULT result;

static void Emit(char c) { std::putchar(c); }
static void Scalar(char c, U x) { Emit(c); floats::Print(x); }
static void Buffer(char c, const void* p, UINT n) {
    Check(p==values);
    Scalar(c,n);
}
static void Array10(char c, float* arg, UINT offset, UINT n) {
    Check(!offset && n==count && n<=5);
    U words=n*(c=='v' ? 4u : 16u);
#ifdef _WIN64
    Check(arg==values);
#else
    // The original starts with an ABI-specific pointer word, followed
    // by fixture-owned stack data. The native path uses the actual array.
    const float* ptr=nullptr;
    std::memcpy(&ptr,arg,sizeof ptr);
    Check(ptr==values && arg!=values);
#endif
    Scalar(c,n);
    for (U i=0;i<words;++i) {
        U bits;
        std::memcpy(&bits,arg+i,sizeof bits);
        // Compare the input pointer word by identity, never by address.
        if (!i) {
#ifdef _WIN64
            Check(bits==floats::Bits(values[0]));
#endif
            continue;
        }
        Check(bits==floats::Bits(values[i]));
        floats::Print(bits);
    }
}

static void Setup9() {
    poolTable.Release=[](ID3DXEffectPool* p) FX_CALL -> ULONG { Check(p==&pool); Emit('p'); return 0; };
    auto& f=effectTable9;
    f.Release=[](ID3DXEffect* e) FX_CALL -> ULONG { Check(e==&effect9); Emit('r'); return 0; };
    f.OnLostDevice=[](ID3DXEffect*) FX_CALL { Emit('L'); return result; };
    f.OnResetDevice=[](ID3DXEffect*) FX_CALL { Emit('R'); return result; };
    f.SetStateManager=[](ID3DXEffect*,ID3DXEffectStateManager* m) FX_CALL {
        Check(m==&manager); Emit('M'); return result;
    };
    f.FindNextValidTechnique=[](ID3DXEffect*,D3DXHANDLE previous,D3DXHANDLE* out) FX_CALL {
        U i=0;
        if (previous) { while (i<5 && previous!=names[i]) ++i; Check(i<5); ++i; }
        Scalar('N',i);
        *out=i<count ? names[i] : nullptr;
        return trial%7==3 && i==1 ? E_FAIL : S_OK;
    };
    f.GetTechniqueDesc=[](ID3DXEffect*,D3DXHANDLE h,D3DXTECHNIQUE_DESC* out) FX_CALL {
        Emit('D');
        out->Name=h;
        return result;
    };
    f.GetTechniqueByName=[](ID3DXEffect*,const char* name) FX_CALL -> D3DXHANDLE {
        std::printf("T(%s)",name);
        if (!std::strcmp(name,"test")) return mode==2 ? nullptr : names[4];
        return mode ? nullptr : names[1];
    };
    f.GetParameterByName=[](ID3DXEffect*,D3DXHANDLE h,const char* name) FX_CALL -> D3DXHANDLE {
        Check(!h); std::printf("V(%s)",name);
        return trial%9 ? key : nullptr;
    };
    f.SetTechnique=[](ID3DXEffect*,D3DXHANDLE h) FX_CALL {
        std::printf("S(%s)",h ? h : "(null)"); return result;
    };
    f.Begin=[](ID3DXEffect*,UINT* passes,DWORD flags) FX_CALL {
        Check(!*passes);
        Scalar('B',flags); *passes=index; return result;
    };
    f.BeginPass=[](ID3DXEffect*,UINT passIndex) FX_CALL { Scalar('P',passIndex); return result; };
    f.CommitChanges=[](ID3DXEffect*) FX_CALL { Emit('!'); return result; };
    f.EndPass=[](ID3DXEffect*) FX_CALL { Emit('E'); return result; };
    f.End=[](ID3DXEffect*) FX_CALL { Emit('e'); return result; };
    f.GetAnnotationByName=[](ID3DXEffect*,D3DXHANDLE h,const char* name) FX_CALL -> D3DXHANDLE {
        std::printf("A(%s,%s)",h ? h : "(null)",name);
        return mode==1 ? nullptr : annot;
    };
    f.GetBool=[](ID3DXEffect*,D3DXHANDLE h,BOOL* out) FX_CALL {
        Check(h==annot); Emit('b'); *out=boolean; return result;
    };
    f.GetInt=[](ID3DXEffect*,D3DXHANDLE h,int* out) FX_CALL {
        Check(h==annot); Emit('i'); *out=number; return result;
    };
    f.GetFloat=[](ID3DXEffect*,D3DXHANDLE h,float* out) FX_CALL {
        Check(h==annot); Emit('f'); *out=value; return result;
    };
    f.GetString=[](ID3DXEffect*,D3DXHANDLE h,const char** out) FX_CALL {
        Check(h==annot); Emit('s'); *out=payload; return result;
    };
    f.GetParameterDesc=[](ID3DXEffect*,D3DXHANDLE h,D3DXPARAMETER_DESC* out) FX_CALL {
        Emit(h==annot ? 'a' : 'd'); out->Bytes=bytes; return result;
    };
    f.GetValue=[](ID3DXEffect*,D3DXHANDLE h,void* out,UINT n) FX_CALL {
        Check(h==annot); Scalar('g',n);
        *static_cast<const char**>(out)=payload; return result;
    };
    f.SetBool=[](ID3DXEffect*,D3DXHANDLE h,BOOL b) FX_CALL { Check(h==(trial%9?key:nullptr)); Scalar('B',b); return result; };
    f.SetInt=[](ID3DXEffect*,D3DXHANDLE,INT i) FX_CALL { Scalar('I',i); return result; };
    f.SetFloat=[](ID3DXEffect*,D3DXHANDLE,float x) FX_CALL { Scalar('F',floats::Bits(x)); return result; };
    f.SetFloatArray=[](ID3DXEffect*,D3DXHANDLE,const float* v,UINT n) FX_CALL { Buffer('f',v,n); return result; };
    f.SetVector=[](ID3DXEffect*,D3DXHANDLE,const D3DXVECTOR4* v) FX_CALL { Buffer('V',v,1); return result; };
    f.SetVectorArray=[](ID3DXEffect*,D3DXHANDLE,const D3DXVECTOR4* v,UINT n) FX_CALL { Buffer('v',v,n); return result; };
    f.SetMatrix=[](ID3DXEffect*,D3DXHANDLE,const D3DXMATRIX* m) FX_CALL { Buffer('M',m,1); return result; };
    f.SetMatrixArray=[](ID3DXEffect*,D3DXHANDLE,const D3DXMATRIX* m,UINT n) FX_CALL { Buffer('m',m,n); return result; };
    f.SetValue=[](ID3DXEffect*,D3DXHANDLE,const void* p,UINT n) FX_CALL { Buffer('w',p,n); return result; };
    f.SetTexture=[](ID3DXEffect*,D3DXHANDLE,IDirect3DBaseTexture9* t) FX_CALL {
        Check(!t || t==&tex9 || (void*)t==&render9 || (void*)t==&cube9);
        Emit(!t ? '-' : t==&tex9 ? 't' : (void*)t==&render9 ? 'r' : 'c');
        return result;
    };
}

static void Setup10() {
    for (auto& t : techniques) t.lpVtbl=&techniqueTable;
    auto& f=effectTable10;
    f.AddRef=[](ID3D10Effect* e) FX_CALL -> ULONG { Check(e==&effect10); Emit('+'); return ++refs; };
    f.Release=[](ID3D10Effect* e) FX_CALL -> ULONG { Check(e==&effect10 && refs); Emit('-'); return --refs; };
    f.GetDesc=[](ID3D10Effect*,D3D10_EFFECT_DESC* out) FX_CALL { Emit('D'); out->Techniques=count; return result; };
    f.GetTechniqueByIndex=[](ID3D10Effect*,UINT i) FX_CALL -> ID3D10EffectTechnique* {
        Scalar('N',i); Check(i<5); return (i+trial)%4 ? &techniques[i] : nullptr;
    };
    f.GetTechniqueByName=[](ID3D10Effect*,const char* name) FX_CALL {
        std::printf("T(%s)",name); return &techniques[trial%5];
    };
    f.GetVariableByName=[](ID3D10Effect*,const char* name) FX_CALL { std::printf("V(%s)",name); return &var; };
    auto& t=techniqueTable;
    t.IsValid=[](ID3D10EffectTechnique* p) FX_CALL -> BOOL { Emit('?'); return ((p-techniques)+trial)%3!=0; };
    t.GetDesc=[](ID3D10EffectTechnique* p,D3D10_TECHNIQUE_DESC* d) FX_CALL {
        Emit('d'); d->Name=names[p-techniques]; d->Passes=index; return result;
    };
    t.GetAnnotationByName=[](ID3D10EffectTechnique*,const char* name) FX_CALL -> ID3D10EffectVariable* {
        std::printf("A(%s)",name); return mode==1 ? nullptr : &annotation;
    };
    t.GetPassByIndex=[](ID3D10EffectTechnique*,UINT i) FX_CALL {
        Scalar('P',i); return &pass;
    };
    passTable.Apply=[](ID3D10EffectPass*,UINT flags) FX_CALL { Scalar('p',flags); return result; };

    auto& v=varTable;
    v.IsValid=[](ID3D10EffectVariable* p) FX_CALL -> BOOL { Check(p==&annotation); Emit('?'); return mode!=2; };
    v.GetAnnotationByName=[](ID3D10EffectVariable* p,const char* name) FX_CALL -> ID3D10EffectVariable* {
        Check(p==&var); std::printf("a(%s)",name); return mode==1 ? nullptr : &annotation;
    };
    v.AsScalar=[](ID3D10EffectVariable*) FX_CALL { Emit('S'); return &scalar; };
    v.AsVector=[](ID3D10EffectVariable*) FX_CALL { Emit('V'); return &vec; };
    v.AsMatrix=[](ID3D10EffectVariable*) FX_CALL { Emit('M'); return &matrix; };
    v.AsString=[](ID3D10EffectVariable*) FX_CALL { Emit('s'); return &text; };
    v.AsShaderResource=[](ID3D10EffectVariable*) FX_CALL { Emit('R'); return &resource; };
    v.SetRawValue=[](ID3D10EffectVariable*,void* p,UINT off,UINT n) FX_CALL {
        Check(!off); Buffer('w',p,n); return result;
    };
    scalarTable.GetBool=[](ID3D10EffectScalarVariable*,BOOL* b) FX_CALL { Emit('b'); *b=boolean; return result; };
    scalarTable.GetFloat=[](ID3D10EffectScalarVariable*,float* x) FX_CALL { Emit('f'); *x=value; return result; };
    scalarTable.GetInt=[](ID3D10EffectScalarVariable*,int* i) FX_CALL { Emit('i'); *i=number; return result; };
    scalarTable.SetBool=[](ID3D10EffectScalarVariable*,BOOL b) FX_CALL { Scalar('B',b); return result; };
    scalarTable.SetFloat=[](ID3D10EffectScalarVariable*,float x) FX_CALL { Scalar('F',floats::Bits(x)); return result; };
    scalarTable.SetInt=[](ID3D10EffectScalarVariable*,int i) FX_CALL { Scalar('I',i); return result; };
    textTable.GetString=[](ID3D10EffectStringVariable*,const char** s) FX_CALL { *s=payload; Emit('G'); return result; };
    vectorTable.SetFloatVector=[](ID3D10EffectVectorVariable*,float* p) FX_CALL { Buffer('V',p,1); return result; };
    vectorTable.SetFloatVectorArray=[](ID3D10EffectVectorVariable*,float* p,UINT off,UINT n) FX_CALL {
        Array10('v',p,off,n); return result;
    };
    matrixTable.SetMatrix=[](ID3D10EffectMatrixVariable*,float* p) FX_CALL { Buffer('M',p,1); return result; };
    matrixTable.SetMatrixArray=[](ID3D10EffectMatrixVariable*,float* p,UINT off,UINT n) FX_CALL {
        Array10('m',p,off,n); return result;
    };
    resourceTable.SetResource=[](ID3D10EffectShaderResourceVariable*,ID3D10ShaderResourceView* r) FX_CALL {
        Check(!r || r==&texView || r==&targetView);
        Emit(!r ? '-' : r==&texView ? 't' : 'r'); return result;
    };
}

} // namespace fx

#undef FX_CALL
