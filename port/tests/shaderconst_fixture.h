#pragma once
#define CINTERFACE
#include <windows.h>
#include <d3dx9.h>
#include "float_fixture.h"
#include <string>

namespace shaderconst {
using U=uint32_t;
static void Check(bool good) { if (!good) std::abort(); }

static IDirect3DDevice9Vtbl deviceMethods{};
static IDirect3DDevice9 device{&deviceMethods};
static ID3DXConstantTableVtbl methods{};
static ID3DXConstantTable tables[4]{{&methods},{&methods},{&methods},{&methods}};
static const char handles[]{"abcd"};
static HRESULT status;
static unsigned releases;

static void PrintData(const void* data,unsigned count) {
    for (unsigned i=0;i<count;++i) {
        U bits;
        std::memcpy(&bits,static_cast<const char*>(data)+4*i,4);
        floats::Print(bits);
    }
}
static HRESULT Emit(char tag,ID3DXConstantTable* table,IDirect3DDevice9* d,D3DXHANDLE h,
                    const void* arg,unsigned words) {
    Check(d==&device);
    unsigned id=unsigned(table-tables);
    Check(id<4 && h==handles+id);
    std::printf("%c%u.%u ",tag,id,words);
    PrintData(arg,words);
    return status;
}
template<char tag,class T>
static HRESULT WINAPI Scalar(ID3DXConstantTable* t,IDirect3DDevice9* d,D3DXHANDLE h,T x) {
    return Emit(tag,t,d,h,&x,1);
}
template<char tag,class T>
static HRESULT WINAPI Value(ID3DXConstantTable* t,IDirect3DDevice9* d,D3DXHANDLE h,const T* v) {
    return Emit(tag,t,d,h,v,sizeof(T)/4);
}
template<char tag,class T>
static HRESULT WINAPI Array(ID3DXConstantTable* t,IDirect3DDevice9* d,D3DXHANDLE h,const T* v,UINT n) {
    return Emit(tag,t,d,h,v,n*(sizeof(T)/4));
}
template<char tag>
static HRESULT WINAPI Registers(IDirect3DDevice9* d,UINT first,const float* v,UINT n) {
    Check(d==&device);
    std::printf("%c%u.%u ",tag,first,n);
    PrintData(v,4*n);
    return status;
}
static ULONG WINAPI Release(ID3DXConstantTable*) { ++releases; return 0; }

static constexpr const char* names[]{
    "Time", "ViewDirection", "ViewPosition", "SunDirection", "FogIntel", "TransposeViewX",
    "TransposeViewY", "ViewProj", "Shadow", "ShadowDepth", "OrthoDepth", "LightPosDist",
    "MapCenter", "ScreenTexOffset", "TextureScroll", "WindDirection", "Matrices", "ShadowColor",
    "SunColor", "GlobalColor", "TeamColor1", "TeamColor2", "FogColor", "FogAmounts",
    "FogDistances", "WaterDiffuse1Movement", "WaterDiffuse2Movement", "WaterNormal1Movement",
    "WaterNormal2Movement", "WaterNormal3Movement", "WaterNormal4Movement", "WaterColor",
    "WaterScales", "WaterLighting", "WaterDepth", "WaterWhiteCap", "WaterWaves", "PointCloudPos",
    "PointCloudScale", "PointCloudLightAmount", "BloomValues", "DepthOfFieldValues",
    "SharpenValues", "FogOfWarHeightValues", "IntelHeightValues", "GaussianSamples",
    "LightDirRamp",
};
static constexpr unsigned numNames=sizeof(names)/sizeof(*names);
struct Case {
    unsigned index,mask,count,regs;
    std::string name,key,lookup;
    bool flag;
    int value;
    float values[48];
    unsigned reg[4];
};

inline void Slot(unsigned i,int v,int p) {
    if (v!=-1 || p!=-1) std::printf("s%u(%d,%d) ",i,v,p);
}
inline void Pair(int v,int p) { std::printf("p%d.%d ",v,p); }
void Test(const Case& trial);

inline int Run(int argc,char** argv) {
    deviceMethods.SetVertexShaderConstantF=Registers<'v'>;
    deviceMethods.SetPixelShaderConstantF=Registers<'p'>;
    methods.Release=Release;
    methods.SetBool=Scalar<'B',BOOL>;
    methods.SetInt=Scalar<'I',int>;
    methods.SetFloat=Scalar<'F',float>;
    methods.SetVector=Value<'V',D3DXVECTOR4>;
    methods.SetVectorArray=Array<'A',D3DXVECTOR4>;
    methods.SetMatrix=Value<'M',D3DXMATRIX>;
    methods.SetMatrixArray=Array<'N',D3DXMATRIX>;
    methods.SetMatrixTransposeArray=Array<'T',D3DXMATRIX>;
    const int count=argc>1 ? std::atoi(argv[1]) : 2048;
    floats::Random random{0x45e080};
    for (int i=0;i<count;++i) {
        Case t{};
        t.index=i%numNames;
        t.name=names[t.index];
        t.key=t.name;
        for (char& c:t.key)
            if (c>='A' && c<='Z') c=char(c-'A'+'a');
        t.mask=random.Next()%4;
        t.count=random.Next()%4;
        t.regs=random.Next()%13;
        t.flag=(random.Next()&1)!=0;
        t.value=int(random.Next());
        for (auto& v:t.values) v=floats::FromBits(random.Next());
        if (i%11==0) t.values[0]=floats::FromBits(0x7f800042u);
        for (auto& r:t.reg) r=random.Next()%64;
        status=i%3 ? S_OK : E_FAIL;
        t.lookup=i%5==0 ? "" : i%5==1 ? "zzz_unknown_key_name" : t.name;
        Test(t);
        std::puts("");
    }
    return 0;
}
} // namespace shaderconst
