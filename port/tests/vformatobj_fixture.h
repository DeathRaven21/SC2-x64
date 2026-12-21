#pragma once
#define CINTERFACE
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>
#include <d3d10effect.h>
#include "float_fixture.h"

using U = uint32_t;
static constexpr U count=19;
static IDirect3DDevice9Vtbl dev9vt{};
static IDirect3DDevice9 dev9{&dev9vt};
static IDirect3DVertexDeclaration9Vtbl declvt{};
static IDirect3DVertexDeclaration9 handles9[count];
static ID3D10DeviceVtbl dev10vt{};
static ID3D10Device dev10{&dev10vt};
static ID3D10EffectVtbl effectvt{};
static ID3D10Effect effect{&effectvt};
static ID3D10EffectTechniqueVtbl techvt{};
static ID3D10EffectTechnique technique{&techvt};
static ID3D10EffectPassVtbl passvt{};
static ID3D10EffectPass pass{&passvt};
static ID3D10InputLayoutVtbl layoutvt{};
static ID3D10InputLayout handles10[count];
static const D3DVERTEXELEMENT9* decl[count];
static const D3D10_INPUT_ELEMENT_DESC* elements[count];
static U lengths[count], index9, type, flags, missing;
static unsigned char signature[256];

static void Check(bool ok) { if (!ok) std::abort(); }

static void PrintDescriptions() {
    for (U i=0; i<count; ++i) {
        for (auto* p=decl[i];; ++p) {
            floats::Print(*p);
            if (p->Stream==255) break;
        }
        std::printf("%u %u ",lengths[i],U(elements[i]!=nullptr));
        for (U j=0; j<lengths[i]; ++j) {
            const auto& e=elements[i][j];
            std::printf("%s %u %u %u %u %u %u ",e.SemanticName,e.SemanticIndex,U(e.Format),
                e.InputSlot,e.AlignedByteOffset,U(e.InputSlotClass),e.InstanceDataStepRate);
        }
        std::putchar('\n');
    }
    Check(elements[14]==elements[12] && elements[15]==elements[13] && !elements[18]);
}

static U Handle(const void* native,bool d3d10) {
    if (!native) return 0;
    for (U i=0; i<count; ++i)
        if (d3d10 ? native==handles10+i : native==handles9+i) return i+1;
    std::abort();
}
static void Print(U id,U index,const void* native,bool d3d10,const U* strides,U n) {
    std::printf("[%u/%u/%u",id,index,Handle(native,d3d10));
    for (U j=0; j<n; ++j) std::printf("/%u",strides[j]);
    std::putchar(']');
}

static ULONG STDMETHODCALLTYPE Release9(IDirect3DVertexDeclaration9* p) {
    std::printf("D%u ",Handle(p,false)); return 0;
}
static ULONG STDMETHODCALLTYPE Release10(ID3D10InputLayout* p) {
    std::printf("L%u ",Handle(p,true)); return 0;
}
static HRESULT STDMETHODCALLTYPE Create9(IDirect3DDevice9* d,const D3DVERTEXELEMENT9* p,
                                         IDirect3DVertexDeclaration9** out) {
    Check(d==&dev9 && index9<count && decl[index9]==p && !*out);
    if (!(missing & (1u<<index9))) *out=handles9+index9;
    ++index9;
    return flags&1 ? E_FAIL : S_OK;
}
static ID3D10EffectTechnique* STDMETHODCALLTYPE Technique(ID3D10Effect* e,UINT index) {
    Check(e==&effect && index==type);
    std::putchar('T');
    return &technique;
}
static ID3D10EffectPass* STDMETHODCALLTYPE Pass(ID3D10EffectTechnique* t,UINT i) {
    Check(t==&technique && i==0);
    std::putchar('P');
    return &pass;
}
static HRESULT STDMETHODCALLTYPE Desc(ID3D10EffectPass* p,D3D10_PASS_DESC* out) {
    Check(p==&pass);
    *out={};
    out->pIAInputSignature=signature+type;
    out->IAInputSignatureSize=flags%220;
    std::putchar('S');
    return flags&2 ? E_FAIL : S_OK;
}
static HRESULT STDMETHODCALLTYPE Create10(ID3D10Device* d,const D3D10_INPUT_ELEMENT_DESC* p,UINT n,
                                          const void* sig,SIZE_T size, ID3D10InputLayout** out) {
    Check(d==&dev10 && p==elements[type] && n==lengths[type]);
    Check(sig==signature+type && size==flags%220 && !*out);
    std::printf("I%u ",unsigned(size));
    if (!(flags&4)) *out=handles10+type;
    return flags&8 ? E_FAIL : S_OK;
}

static void Tables();
static void Exercise(U replacement, U hold);
static int Run(int n) {
    declvt.Release=Release9;
    layoutvt.Release=Release10;
    for (U i=0; i<count; ++i) {
        handles9[i].lpVtbl=&declvt;
        handles10[i].lpVtbl=&layoutvt;
    }
    dev9vt.CreateVertexDeclaration=Create9;
    dev10vt.CreateInputLayout=Create10;
    effectvt.GetTechniqueByIndex=Technique;
    techvt.GetPassByIndex=Pass;
    passvt.GetDesc=Desc;
    Tables();
    PrintDescriptions();
    floats::Random rng{0x1d6245cb};
    for (int i=0; i<n; ++i) {
        type=U(i)%count;
        flags=rng.Next();
        missing=i==0 ? 0u : i==1 ? ~0u : rng.Next();
        index9=0;
        const U next=rng.Next()%count;
        Exercise(next,rng.Next()%count);
        Check(index9==count);
        std::putchar('\n');
    }
    return 0;
}
