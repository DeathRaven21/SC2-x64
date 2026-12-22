#include "frontend_scene.h"
#include "gsm_game.h"
#include "../skirmishlaunch_fixture.h"

namespace skirmishlaunch {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U taskSlot=0x18f6ffc;
static U __cdecl Valid() { return trial.Current(); }
static U __fastcall SubmitSettings(U p,U,U value,U index) {
    Check(p==Word(0x18f60b4));
    Submit(Word(value+0x14),index,Word(value+0x20));
    return 1;
}
static U __fastcall Attempt(U p,U,U force) {
    Check(p==Word(0x18f60b4));
    return Launch(force);
}
static void __stdcall Prompt(const char* msg,const char* ok,U a,U b,U c,U d,U e,U f,U g,U pause) {
    Check(!a && !b && !c && !d && !e && !f && !g);
    Dialog(msg,ok,pause);
}
static U TaskState(U task) {
    U state=Word(task);
    Check(state && !Word(task+4) && !Word(state+0x48));
    Check(!std::strcmp(reinterpret_cast<Text*>(state+8)->c_str(),"Preload Loading Movies"));
    Check(Word(state+0x30)==0xc6dc70);
    return state;
}
extern "C" __attribute__((used)) void __cdecl QueueSkirmishMovies(U task) {
    Check(task==Word(taskSlot));
    TaskState(task);
    Queued();
}
static __attribute__((naked)) void Queue() {
    asm volatile("pushl %esi;call _QueueSkirmishMovies;addl $4,%esp;ret");
}
// The job remains pending. It has no worker thread or pending I/O.
static void __stdcall Drop(U task) {
    U state=TaskState(task);
    stats32::Take(*reinterpret_cast<Text*>(state+8));
    Call(0xbbc8a0,{},{state});
    Word(task)=0;
}
static void Prepare() {
    frontend32::Prepare();
    stats32::PrepareValues(true);
    frontend32::localize=Loc;
    HookJump(0xaea870,reinterpret_cast<void*>(Valid));
    HookJump(0xad6760,reinterpret_cast<void*>(SubmitSettings));
    HookJump(0xad6c60,reinterpret_cast<void*>(Attempt));
    HookJump(0xc88080,reinterpret_cast<void*>(Prompt));
    HookJump(0x414f20,reinterpret_cast<void*>(Queue));
    HookJump(0x414d50,reinterpret_cast<void*>(Drop));
}
struct Original {
    Original() {
        gsmgame::Record game;
        U g=P(&game);
        Word(g+0x14)=99;
        Byte(g+0x80)=trial.Capacity();
        Byte(g+0x1b7)=trial.DLC();
        Call(0x405770,{0,g+0xa0},{P(trial.Victory()),U(std::strlen(trial.Victory()))});
        Call(0x405770,{0,g+0xe0},{P(trial.Spawn()),U(std::strlen(trial.Spawn()))});
        for (U j=0;j<trial.Count();++j) {
            gsmgame::PlayerPair pair{j,{}};
            U p=P(&pair.data);
            Word(p+0x10)=trial.Index(j);
            Word(p+0x1c)=trial.Color(j);
            Word(p+0x24)=trial.Team(j);
            Byte(p+0x28)=j;
            Byte(p+0x2a)=trial.Human(j);
            Byte(p+0x2b)=trial.Observer(j);
            Byte(p+0x2d)=trial.Ready(j);
            Byte(p+0x35)=trial.Position(j);
            Byte(p+0x3c)=trial.PlayerDLC(j);
            U out[2]{};
            Check(Call(0xadd560,{g+0x18,0,0,0,P(out)},{P(&pair)})==P(out));
        }
        Word(0x18f60b4)=trial.Host()?Call(0xad5420,{},{g,27}):Call(0xad53c0);
        Byte(0x18ca540)=trial.Controller();
        Check(!Word(taskSlot));
    }
    bool Request() { return Call(0xc7c6f0)&255; }
    bool Pending() const { return Word(taskSlot)!=0; }
    ~Original() {
        Call(0xa803b0,{taskSlot});
        U session=Word(0x18f60b4);
        Word(0x18f60b4)=0;
        Call(bvser32::Slot(session,2),{0,session},{1});
    }
};
} // namespace skirmishlaunch
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    skirmishlaunch::Prepare();
    return skirmishlaunch::Run<skirmishlaunch::Original>(argc,argv);
}
