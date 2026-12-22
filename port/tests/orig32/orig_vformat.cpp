#include "orig32.h"
#include "../vformat_fixture.h"
#include <windows.h>

static U Half(U bits) {
    uint16_t result=0;
    Check(Call(0xfb9e9a,{},{P(&result),P(&bits),1})==P(&result));
    return result;
}
static U table[15], *device=table;
static U formats[]{0x152b6b0,0x152b6b4,0x152b6b8};
static U Slot(U which,U n) { return (*reinterpret_cast<U**>(formats[which]))[n]; }
static U* __thiscall Context(U** ptr) {
    Check(ptr==&device);
    static U ctx[6]{};
    ctx[1]=sample.api;
    ctx[4]=(U(ReadCapability())<<8)|(((sample.capabilities>>13)&1)<<16);
    return ctx;
}
static U* __thiscall Format(U** ptr, U* out, U type) {
    Check(ptr==&device);
    floats::Print(type);
    out[0]=sample.fail ? 0 : type;
    out[1]=sample.fail ? 0 : type+0x40;
    return out;
}
static void ProbeFormats() {
    *reinterpret_cast<uint8_t*>(0x151ffa5)=(sample.capabilities>>15)&1;
    *reinterpret_cast<uint8_t*>(0x151deef)=(sample.capabilities>>14)&1;
    reads=0;
    const U f=Call(0xb99470,{0,0,0,0,0,U(sample.influences)});
    U which=0;
    if (f) {
        while (which<3 && formats[which]!=f) ++which;
        Check(which!=3);
        ++which;
    }
    floats::Print(which);
    floats::Print(reads);
    floats::Print(Call(0xb99440)&255);
    floats::Print(Call(0xb99410)&255);
    for (U i=0; i<3; ++i) {
        Regs self{0,formats[i]};
        floats::Print(Call(Slot(i,1),self,{U(sample.influences)})&255);
        for (U j : {2u,3u}) {
            U out[2]{};
            Check(Call(Slot(i,j),self,{P(out)})==P(out));
            Check(out[1]==(sample.fail ? 0 : out[0]+0x40));
            floats::Print(out[0]);
        }
    }
    floats::Print(reads);
}
static void Pack(U which, int stream, void* dest) {
    Regs self{0,formats[which]};
    floats::Print(Call(Slot(which,4),self,{U(stream)}));
    Call(Slot(which,5),self,{U(stream),P(dest),P(&sample.vertex)});
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HMODULE dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto half=GetProcAddress(dll,"D3DXFloat32To16Array");
    if (!half) return 3;
    SetImport(0x10c5a84,reinterpret_cast<void*>(half));
    table[2]=P(reinterpret_cast<void*>(&Context));
    table[14]=P(reinterpret_cast<void*>(&Format));
    *reinterpret_cast<U*>(0x18f3238)=P(&device);
    Check(Call(0xba90c0)==formats[0]);
    Check(Call(0xba92a0)==formats[1]);
    Check(Call(0xbb7510)==formats[2]);
    int result=Run(argc>1 ? std::atoi(argv[1]) : 100);
    for (U i=0;i<3;++i) {
        Check(Call(Slot(i,0),{0,formats[i]},{0})==formats[i]);
        Check(*reinterpret_cast<U*>(formats[i])==0x13a7638);
    }
    FreeLibrary(dll);
    return result;
}
