#include "script_state.h"
#include "bvser.h"
#include "taskcounts.h"
#include "diskwatch_probe.h"
#include "console.h"
#include "../userluastate_fixture.h"

namespace userluastate {
using namespace bvser32;
static void __cdecl Once() {}
static void Output(U,const char* s) { std::printf("[%s]",s); }
static U form[3][5],vt[1];
constexpr U state=0x1937374,stage=0x1937360;
static void __thiscall Apply(U self,U wrapper) {
    Check(wrapper==state && Word(0x18ca654)==state && Call(0xac1100)==wrapper);
    Check(Word(0x18c98f4)==stage && Word(wrapper+20)==stage);
    Check(!watch32::Empty() && taskcounts32::Count(0x4f5660)==1);
    for (U i=0;i<3;++i) if (self==P(form[i])) {
        Applied(i+1,Word(0x152828c)&1,Word(0x152829c)&1);
        return;
    }
    std::abort();
}
static void Prepare() {
    taskcounts32::Prepare();
    stats32::PrepareValues(true);
    watch32::Install();
    Redirect();
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0xefdfec,reinterpret_cast<void*>(console32::IgnoreExit));
    for (U fn:{0x10985e0,0x10657f0,0x1065810,0x1065850,0x1065870,0x10658a0,0x10658e0,
               0x1065920,0x1065940,0x1065970,0x10659b0,0x1065c60,0x1065e00,0x1065e20,
               0x1065e60,0x1065e90,0x1065ed0,0x407fc0,0x408320,0x1066150,0x1066170,0x10661a0}) Call(fn);
    Call(0xb661b0);
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    for (U fn:{0x1066540,0x1066560,0x10668e0,0x107fdf0}) Call(fn);
    vt[0]=P(reinterpret_cast<void*>(Apply));
    for (U i=0;i<3;++i) {
        Call(0x501420,{P(form[i]),i==2?0x1528294u:0x1528284u},{P("name"),P("class"),P("help")});
        form[i][0]=P(vt);
    }
    Call(0x108e560);
    auto* cmd=console32::FindCommand("lua");
    Check(cmd && cmd->value==0xac1270);
    std::printf("%s %s\n",cmd->name,cmd->help);
}
struct Host {
    bool Ready() {
        bool init=Word(0x18ca654)!=0;
        Check(init==!watch32::Empty());
        Check(taskcounts32::Count(0x4f5660)==int(init));
        return init;
    }
    void Execute(const char* s) { console32::ExecuteCommand(s); }
    void Tick() { Call(0x408ec0,{0,stage}); }
    void Verify(const std::string& s) {
        U L=Word(state+28);
        Check(Call(0xac1100)==state && !Call(0x41f670,{},{L}));
        Check(!script32::Run(L,s.c_str(),"@fixture") && !Call(0x41f670,{},{L}));
    }
};
} // namespace userluastate

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    userluastate::Prepare();
    console32::Handler handler(1,userluastate::Output);
    handler.Add();
    userluastate::Host h;
    userluastate::Run(h,argc>1?std::atoi(argv[1]):1024);
    Call(0x10be880);
    userluastate::Check(watch32::Empty() && !taskcounts32::Count(0x4f5660));
    Call(0x10be890);
    Call(0x10be8a0);
    userluastate::Check(!console32::FindCommand("LUA"));
    console32::FinishCommands();
    for (auto fn:{0x109bb20,0x109baf0,0x109ba90}) Call(fn);
}
