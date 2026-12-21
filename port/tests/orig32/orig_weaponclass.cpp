#include "weapon_script.h"
#include "unit_runtime.h"
#include "../weaponclass_fixture.h"
#include <cstdarg>

namespace weaponclass {
using bvser32::Word;
static U disk[23],obj,vt[6];
static void __cdecl Once() {}
static bool __thiscall GetInfo(U self,const char* name,U meta) {
    Check(self==P(&obj) && !meta);return Info(name);
}
static void __cdecl Log(const char* fmt,...) {
    char text[512];
    va_list args;
    va_start(args,fmt);std::vsnprintf(text,sizeof text,fmt,args);va_end(args);
    Warning(text);
}
static int __cdecl Format(char* dest,size_t count,const char* fmt,va_list args) {
    return _vsnprintf(dest,count,fmt,args);
}
static void SetText(U address,const char* text) {
    Word(address+24)=15;
    Call(0x405770,{0,address},{P(text),U(std::strlen(text))});
}
struct Original {
    script32::State vm;
    unit32::Unit unit;
    U body[0x900/4]{},bp[0x3c0/4]{},u=unit.Obj();
    Original() {
        // The exception path returns an empty object to the fallback lookup.
        U info=Word(Word(0x7e8366)+1),block=Word(info+16),entry=Word(block+16);
        Check(Word(info)==0x19930522 && Word(info+12)==1 && Word(block+12)==1);
        Check(Word(entry)==8 && !std::strcmp(reinterpret_cast<const char*>(Word(entry+4)+8),".?AVruntime_error@std@@"));
        Check(Word(entry+12)==0x7e8570 && Word(0x7e857b)==0x7e8580);
        HookJump(0x47b920,reinterpret_cast<void*>(Once));
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
        HookJump(0xf21edc,reinterpret_cast<void*>(Format));
        Word(0x18ca488)=P(disk);disk[22]=P(&obj);
        obj=P(vt);vt[5]=P(reinterpret_cast<void*>(GetInfo));
        Check(!vm.Run(setup));
        U original=Word(u+8);
        Call(0x4fb060,{},{u+8});Word(u+8)=original;
        scripttask32::Attach(vm,u+8,"unit");
        Word(u+0x19c)=P(body);SetText(P(body)+8,"actor");
        U meta[5]{};
        Check(Call(0x7e8d40)==0x1577dbc);
        Call(0x107c980);
        Check(Call(0x7e85d0,{0,0,0,0,P(vm.wrapper),P(meta)})==P(meta) && meta[1]==5);
        Call(0x41f710,{0,P(meta)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
    }
    void Run(const Sample& s) {
        Check(!vm.Run(s.Start().c_str()));
        SetText(P(bp)+0x2e8,s.label);SetText(P(bp)+0x304,s.path);SetText(P(bp)+0x320,s.cls);
        weaponunit32::Weapon gun;
        U w=gun.Obj();
        Call(0x4fb060,{},{w+16});Word(w+16)=0x137b050;
        Word(w+0x48)=P(bp);Word(w+0x54)=u;Word(w+0x94)=s.slot;
        Call(0x7dd710,{},{w});
        bool attached=Word(w+0x34)==5;
        if (attached) Call(0x6381f0,{},{w+16,P("Probe")});
        Check(!vm.Top() && !vm.Run("finish()"));
        U L=vm.Get();Call(0x46f8c0,{},{L,P("result")});
        std::printf("%u[%s]",U(attached),reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        Call(0x4fb400,{},{w+16});
        for (U off:{0x2e8,0x304,0x320}) Call(0x4034a0,{0,P(bp)+off});
    }
    ~Original() {
        Call(0x4034a0,{0,P(body)+8});Call(0x4fb400,{},{u+8});
    }
};
} // namespace weaponclass
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=weaponclass::Cases<weaponclass::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}