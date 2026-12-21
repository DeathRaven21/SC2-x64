#include "script_state.h"
#include "bvser.h"
#include "taskcounts.h"
#include "diskwatch_probe.h"
#include "statvalues.h"

namespace scrdisk {
using namespace bvser32;
static U type,fs,vt[5],disk[23];
static void Check(bool ok) { if (!ok) std::abort(); }
static void __cdecl Once() {}
static unsigned errors;
// Avoid unwinding through the non-native exception runtime. The tested
// original pcall returns an error and the original code restores the stack.
static void __cdecl ErrorFromLua(U) { ++errors; }
static U __thiscall ToVirtual(U self,stats32::Text* out,const char* path) {
    Check(self==P(&fs));
    stats32::Init(*out,(std::string("/v/")+path).c_str());
    return P(out);
}
static void Prepare() {
    taskcounts32::Prepare();
    stats32::PrepareValues(true);
    watch32::Install();
    Redirect();
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0xed0e50,reinterpret_cast<void*>(ErrorFromLua));
    Word(0x18ca488)=P(disk);
    disk[22]=P(&fs);
    fs=P(vt);
    vt[4]=P(reinterpret_cast<void*>(ToVirtual));
    for (U fn:{0x10985e0,0x10657f0,0x1065810,0x1065850,0x1065870,0x10658a0,0x10658e0,
               0x1065920,0x1065940,0x1065970,0x10659b0,0x1065c60,0x1065e00,0x1065e20,
               0x1065e60,0x1065e90,0x1065ed0,0x407fc0,0x408320,0x1066150,0x1066170,0x10661a0}) Call(fn);
    Call(0xb661b0);
    type=Lookup(0x1530dc8);
    Check(Word(type+8)==0x50 && Word(type+0x10)==0x4f4f20 && Word(type+0x18)==0x4f50b0);
    Check(Word(type+0x50)==0x4f57b0 && Word(Word(type+0x2c)+4)==Lookup(0x151d250));
    Check(std::strcmp(reinterpret_cast<const char*>(Call(Slot(type,3),{0,type})),"ScrDiskWatcherTask")==0);
    U ref[2]{};
    Call(0x4f57d0,{0,0,0,0,P(ref)});
    Check(!ref[0] && ref[1]==type);
    U tagged[2]{};
    Call(0x4f5aa0,{},{U(-17),P(tagged)});
    Check(tagged[0]==3 && tagged[1]==0xc1880000);
    Call(0x4f57b0,{},{0});
}
struct Session {
    script32::State vm;
    U task=0,root[2]{P(vm.wrapper),Lookup(0x1530854)};
    void Run(const std::string& s) { Check(!vm.Run(s.c_str()) && !vm.Top()); }
    void Begin() {
        Check(watch32::Empty());
        task=Call(0x4f5160,{},{P(std::calloc(1,0x50)),root[0]});
        U ref[2]{};
        Call(0x4f57d0,{task,0,0,0,P(ref)});
        Check(ref[0]==task && ref[1]==type);
    }
    void End() {
        Call(Word(type+0x50),{},{task});
        task=0;
        Check(!taskcounts32::Count(0x409980) && !taskcounts32::Count(0x4f5660) && watch32::Empty());
    }
    void Send(const std::string& path,U n) {
        watch32::SendEvent(reinterpret_cast<watch32::Listener*>(task+32),path.c_str(),n,60);
    }
    void Tick() {
        Check(Word(task+28)==root[0] && !watch32::Empty() && Word(task+44)==P(watch32::host));
        Check(taskcounts32::Count(0x409980)==1 && taskcounts32::Count(0x4f5660)==1);
        Call(0x4f5ac0,{},{vm.Get(),U(-5)});
        Check(Call(Slot(task,1),{0,task})==1 && vm.Top()==1);
        Call(0x426690,{},{vm.Get(),1});
    }
    void Save(FILE* f,bool alt) {
        Writer a(f);
        Call(0xb67050,{P(root),0,0,0,0,P(&a)});
        U result[]{0,1};
        if (alt) Call(0x4f4fd0,{task,0,0,0,P(result),P(&a)});
        else Call(Word(type+0x10),{},{P(&a),task,0,0,P(result)});
        Check(result[0]==1 && !result[1]);
    }
    void Load(FILE* f) {
        Reader a(f);
        Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(root)});
        U result[]{0,0,0,0,0,1};
        Call(Word(type+0x18),{},{P(&a),0,0,P(result)});
        Check(result[0] && result[1]==type && result[4]==1 && !result[5]);
        task=result[0];
    }
    std::string Result() {
        U obj[5]{};
        Call(0xed2bc0,{0,P(vm.wrapper)},{P(obj),P("__diskwatch")});
        Check(Call(0x4f5ba0,{0,P(obj)})==1);
        Call(0x422870,{0,P(obj)});
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::string s=reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)}));
        Call(0x426690,{},{vm.Get(),1});
        return s;
    }
};
} // namespace scrdisk
#include "../scr_disk_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scrdisk::Prepare();
    int count=argc>1?std::atoi(argv[1]):2048;
    int rc=scrdisk::Run(count,"scrdisk32.tmp");
    if (count>=4 && !scrdisk::errors) return 1;
    for (auto fn:{0x109bb20,0x109baf0,0x109ba90}) Call(fn);
    return rc;
}
