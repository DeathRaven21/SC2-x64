#include "script_state.h"
#include "height_map.h"
#include "bvser.h"
#include "../cameradefaults_fixture.h"
#include <cstring>

namespace camdefaults {
using bvser32::Word;
struct Original {
    script32::State vm;
    terrain32::Map heights{256,256};
    U map[0x1578/4]{P(&heights),0,0,0,256,256},session[0x600/4]{},army[0x200/4]{},owner=P(army);
    U raw[3][0x1100/4]{},cameras[3]{P(raw[0]),P(raw[1]),P(raw[2])};
    U vtable[10]{},settingsObj=P(vtable);
    U registry=Call(0x9c12a0);
    static int __thiscall Preference(U*,U,int fallback) { return fallback; }
    Original() {
        vtable[4]=vtable[9]=P(reinterpret_cast<void*>(Preference));
        Word(0x18f1c90)=P(&settingsObj);
        Word(0x18ca63c)=P(session);
        Word(0x18ca540)=0;
        session[0x28/4]=P(vm.wrapper);
        session[0x408/4]=P(&owner);
        for (int i=0;i<3;++i) {
            U c=cameras[i];
            Word(c)=0x1393e24;
            Word(c+4)=Word(c+8)=c+4;
            auto name=i==1 ? "MiniMap" : "WorldCamera";
            std::strcpy(reinterpret_cast<char*>(c+0x5cc),name);
            Word(c+0x5dc)=std::strlen(name);
            Word(c+0x5e0)=15;
            Word(c+0x5e4)=P(map);
            Word(c+0xb50)=floats::Bits(float(800+64*i)/600);
            Word(c+0x10ec)=i!=1;
        }
        All(3);
    }
    ~Original() {
        Word(registry+4)=Word(registry+8)=Word(registry+12)=0;
        Word(0x18f1c90)=Word(0x18ca63c)=0;
    }
    void ScriptText(const std::string& script) {
        if (vm.Run(script.c_str(),"@defaults")) std::abort();
    }
    void List(int first,int count) {
        Word(registry+4)=P(cameras+first);
        Word(registry+8)=Word(registry+12)=P(cameras+first+count);
    }
    void Load(int mode) {
        if (mode==2) List(1,1);
        else List(0,3);
        if (mode==0) {
            U module[7]{0,P("/lua/system/CameraDefaults.lua"),0,0,0,30,31};
            U table[7]{0,P("CurrentCameraDefaults"),0,0,0,21,31};
            Call(0x9bc250,{0,0,0,0,P(table)},{cameras[1],P(vm.wrapper),P(module)});
        } else Call(0x9c5810);
    }
    void All(int count) {
        List(0,count);
        Call(0x9c1230,{},{registry});
    }
    void Verify() {
        if (vm.Top()) std::abort();
        Call(0x46f8c0,{},{vm.Get(),P("n")});
        Print(U(CallF(0x41ff90,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
    void Report() const {
        for (U off:{0xd0,0xd4,0xd8,0xdc,0xe0,0xe4,0xe8,0xec,0xf0,0xf8,0xfc,
                    0x100,0x104,0x110,0x114,0x124,0x128,0x12c,0x130,0x134,0x138,0x120})
            Print(Word(0x1526900+off));
        for (U addr:{0x1526942,0x1526943,0x1526a1c}) Print(Word(addr)&255);
        for (U c:cameras)
            for (U off:{0xb68,0xb6c,0xb60,0xb58,0xb70}) Print(Word(c+off));
    }
};
} // namespace camdefaults

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    for (unsigned f:{0x10671e0,0x10647a0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,
                     0x1098220,0x1088210,0x10881f0}) Call(f);
    camdefaults::Original run;
    return camdefaults::Cases(argc,argv,run);
}