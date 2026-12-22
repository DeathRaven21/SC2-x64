#pragma once
#include "camera_script.h"
#include "camera.h"
#include "height_map.h"
#include "../camregion_fixture.h"
#include <windows.h>

namespace camregion {
using bvser32::Word;
using bvser32::Slot;
struct Original {
    script32::State state;
    terrain32::Map heights{width,height};
    U map[0x1578/4]{P(&heights),0,0,0,width,height},session[0x600/4]{},army[0x200/4]{},owner=P(army);
    U vtable[10]{},preferences=P(vtable);
    U registry=Call(0x9c12a0),c=0;
    static int __thiscall Preference(U*,U,int fallback) { return fallback; }
    explicit Original(bool tracking=false) {
        Fill(heights);
        vtable[4]=vtable[9]=P(reinterpret_cast<void*>(Preference));
        Word(0x18f1c90)=P(&preferences);
        Word(0x18ca63c)=P(session);
        session[0x28/4]=P(state.wrapper);
        session[0x408/4]=P(&owner);
        for (U fn:{0x1087e90,0x1087ea0,0x1087ec0,0x1087f30,0x1087ff0,0x1088040,0x1088050,0x1088060})
            Call(fn);
        if (tracking)
            for (U fn:{0x1087ed0,0x1087ee0,0x1087ef0}) Call(fn);
        for (U b=Word(0x1528298);b;b=Word(b+16)) {
            Call(Slot(b,0),{0,b},{P(state.wrapper)});
            if (b==0x18ecdac) break;
        }
        if (state.Top()) Call(0x426690,{},{state.Get(),U(state.Top())});
        Check(!state.Top());
    }
    ~Original() {
        Word(0x18f1c90)=Word(0x18ca63c)=Word(0x18ca540)=0;
    }
    void Script(const std::string& script) {
        if (state.Run(script.c_str(),"@region")) {
            std::fprintf(stderr,"%s\n",reinterpret_cast<char*>(Call(0x41b060,{},{state.Get(),U(-1)})));
            Check(false);
        }
        Check(!state.Top());
    }
    void Start(int i) {
        Script(module);
        session[0x474/4]=17+i;
        session[0x47c/4]=Bits(.375f);
        Word(0x18ca540)=0;
        c=Call(0x9c1090,{0,0,0,0,0,registry},{P("WorldCamera"),P(map),P(state.wrapper)});
        Word(0x18ca540)=i%2;
        Check(c && !state.Top());
    }
    void Record() {
        for (U off:{0xb58,0xb5c,0xb60,0xb64,0xb68,0xb6c,0xb70,0xb74,0xb78,0xbb0,0xc3c})
            Print(Word(c+off));
        for (U offset:{0xb94,0xbb4}) {
            gpg::Vector3 v;
            std::memcpy(&v,reinterpret_cast<void*>(c+offset),sizeof v);
            Print(v);
        }
        gpg::AxisAlignedBox box;
        std::memcpy(&box,reinterpret_cast<void*>(c+0xc08),sizeof box);
        Print(box);
        gpg::Vector3 start;
        std::memcpy(&start,reinterpret_cast<void*>(c+0xc54),sizeof start);
        Print(start);
        for (U off=0xc60;off<=0xc78;off+=4) Print(Word(c+off));
        for (U off:{0x10,0xb55,0xc4c,0x10e5,0x10e6}) Print(Word(c+off)&255);
        for (U off:{0xd0,0xd4,0xd8,0xdc,0xe0,0xe4,0x114,0x120}) Print(Word(0x1526900+off));
    }
    void Finish() {
        Call(0x9c1390,{0,c});
        c=0;
        Script("assert(not GetCamera('WorldCamera')) c=nil");
    }
};

template<class RunTest> int WithCamera(int argc,char** argv,RunTest test) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    for (unsigned f:{0x10671e0,0x10647a0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x1098220,0x1088210,0x10881f0}) Call(f);
    bvser32::Word(0x18ca540)=bvser32::Word(0x18ca54c)=0;
    script32::Runtime runtime;
    camerascript32::Setup();
    Call(0x5046e0);
    Call(0x1066630);
    camref::Check(Call(0x9c8f60)==0x1577eac);
    Call(0x10881c0);
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    int status=test(argc,argv);
    camerascript32::Finish();
    FreeLibrary(dll);
    return status;
}
} // namespace camregion
