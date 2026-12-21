#pragma once
#include "geometree.h"
#include "engine_stats.h"
#include "../groundmesh_fixture.h"
#include <windows.h>

namespace groundmesh {
static U service[16],device[16],*graphics=device,methods[57],*world=methods;
static U session[14],terrain[2],trees[3],data[3],nil[24];
inline U& Word(U a) {return *reinterpret_cast<U*>(a);}
template<class F> U Fn(F f) { return P(reinterpret_cast<void*>(f)); }
static U __thiscall Graphics(U) { return P(&graphics); }
static U __thiscall Land(U) { return P(terrain); }
static U* __thiscall Load(U,U* result,U text,U p,U allow) {
    Check(text && !p && allow);
    result[0]=text;
    result[1]=0;
    return result;
}
struct Info {
    Vector3 position,size,rotation;
    stats32::Text textures[2];
    U limited,lod,expires;
    stats32::Text type;
    U id,army,order;
};
static_assert(sizeof(Info)==0x90);
static void Prepare() {
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto bind=[&](U slot,const char* name) {
        auto f=dll?GetProcAddress(dll,name):nullptr;
        Check(f);
        SetImport(slot,reinterpret_cast<void*>(f));
    };
    bind(0x10c5a84,"D3DXFloat32To16Array");
    bind(0x10c5a74,"D3DXMatrixRotationZ");
    bind(0x10c5a70,"D3DXMatrixRotationX");
    bind(0x10c5a6c,"D3DXMatrixLookAtRH");
    bind(0x10c5a64,"D3DXMatrixMultiply");
    bind(0x10c5a40,"D3DXMatrixRotationY");
    *reinterpret_cast<unsigned char*>(0x1937314)=1;
    Word(0x18f9760)=P(service);
    service[14]=Fn(Graphics);
    device[11]=Fn(Load);
    Word(0x18ca5c0)=P(session);
    session[13]=P(&world);
    methods[56]=Fn(Land);
    terrain[0]=P(trees);
    terrain[1]=P(data);
    Word(0x18ed400)=P(nil);
    nil[0]=nil[1]=nil[2]=P(nil);
    nil[22]=0x101;
}
} // namespace groundmesh
