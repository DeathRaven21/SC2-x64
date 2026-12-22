#include "blueprint_types.h"
#include "console.h"
#include "../uistate_fixture.h"

namespace uistate {
using bvser32::Word;
using bvser32::Slot;
static void Catch(U fn,U thunk,U target) {
    U info=Word(Word(fn+6)+1);
    Check(Word(info)==0x19930522 && Word(info+12)==1);
    U block=Word(info+16),entry=Word(block+16);
    Check(Word(block+12)==1 && Word(entry+12)==thunk);
    Check(!std::strcmp(reinterpret_cast<const char*>(Word(entry+4)+8),".?AVruntime_error@std@@"));
    Check(Call(thunk)==target);
}
static void Catches() {
    // The offline runner has no MSVC unwinder. Verify catch blocks and
    // continuation addresses here and exercise script errors on the port.
    Catch(0xa3adc0,0xa3af0a,0xa3af10);
    Catch(0xa3af40,0xa3b0a9,0xa3b0af);
    Catch(0xa3b0d0,0xa3b24d,0xa3b253);
    Catch(0xa3b270,0xa3b3e5,0xa3b3eb);
    Catch(0xa3b400,0xa3b569,0xa3b56f);
    Catch(0xa3b590,0xa3b6f4,0xa3b6fa);
    Catch(0xa3b9f0,0xa3bc87,0xa3bc76);
    Catch(0xa3bc90,0xa3bde1,0xa3bdd0);
    Catch(0xa3bdf0,0xa3bf38,0xa3bf27);
    Catch(0xa3bf50,0xa3c098,0xa3c09e);
    Catch(0xa3c0c0,0xa3c214,0xa3c203);
    Catch(0xa3c430,0xa3c57a,0xa3c580);
    Catch(0xa3d660,0xa3d82b,0xa3d831);
}
struct Original {
    static inline Original* instance=nullptr;
    U controller[16]{},vt[3]{};
    script32::State user,game;
    console32::Command cmds[6]{};
    bool accept=false;
    static bool __thiscall ResetUI(U* self,U state) {
        Check(self==instance->controller);
        bool player=state==P(instance->game.wrapper);
        Check(player || state==P(instance->user.wrapper));
        Reset(player,Word(0x18ca5cc));
        self[12]=state;
        return instance->accept;
    }
    static void __cdecl Noop(const console32::Args*) {}
    Original() {
        Catches();
        instance=this;
        vt[2]=P(reinterpret_cast<void*>(ResetUI));
        controller[0]=P(vt);
        Word(0x18ca5d0)=P(controller);
        Word(0x18ca654)=controller[12]=P(user.wrapper);
        for (U f:{0xb5d550,0x108b180,0xb661b0}) Call(f);
        U t=bptest::Describe(0x156e9cc,4);
        Check(Call(Slot(t,8),{0,t})==t && t==0x18ef300 && Call(0xa4a9e0)==t);
        std::printf("%s",reinterpret_cast<char*>(Word(t+0x64)));
        for (U p=Word(t+0x6c);p<Word(t+0x70);p+=8)
            std::printf(" %d=%s",Word(p),reinterpret_cast<char*>(Word(p+4)));
        std::puts("");
        for (U i=0;i<6;++i) console32::MakeCommand(cmds[i],commands[i],"",P(reinterpret_cast<void*>(Noop)));
        for (U f:{0x1066560,0x108b1a0,0x108b1b0,0x108b1c0,0x108b2e0}) Call(f);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                     reinterpret_cast<char*>(Word(p+12)));
        for (auto* vm:{&user,&game}) {
            Call(0x500e80,{0x1528294,0,0,0,0,P(vm->wrapper)});
            blueprint32::Run(*vm,script);
        }
    }
    ~Original() {
        for (auto& cmd:cmds) console32::Destroy(cmd);
        Word(0x18ca654)=Word(0x18ca5d0)=0;
        U tmp[30]{};
        Call(0x41f430,{},{P(tmp)});
        tmp[0]=Word(0x18ef300);
        Call(Slot(P(tmp),2),{0,P(tmp)},{0});
        Call(0x10bc990);
        Check(tmp[0]==0x131f4a4 && Word(0x18ef300)==0x131f4a4);
    }
    void Begin(Trial t) {
        accept=t.Reset();
        for (auto* vm:{&user,&game}) blueprint32::Run(*vm,t.Begin());
    }
    bool BeginUI(Trial t) {
        switch (t.Op()) {
        case 0:return Call(0xa3adc0)&255;
        case 1:return Call(0xa3af40)&255;
        case 2:return Call(0xa3b0d0,{},{P("host"),U(t.Index()),P("one"),P("two"),P("three")})&255;
        case 3:return Call(0xa3b270,{},{P("join"),P("address"),P("name")})&255;
        case 4:return Call(0xa3b400)&255;
        case 5:return Call(0xa3b590,{0,P(game.wrapper)})&255;
        case 6:blueprint32::Run(user,"assert(select('#',EngineStartSplashScreens())==0)");break;
        case 7:blueprint32::Run(user,"assert(select('#',EngineStartFrontEndUI())==0)");break;
        }
        return true;
    }
    int Current() const { return int(Word(0x18ca5cc)); }
    void Notify(Trial t) {
        console32::TempArgs args;
        for (auto& x:t.Names()) args.Push(x.c_str());
        Call(0xa3b9f0,{},{U(t.Speed()),P(&args)});
        Call(0xa3bc90,{},{U(t.Index()),U(t.Speed())});
        Call(0xa3bdf0);
        Call(0xa3c0c0,{},{t.i%2,t.i*17,t.i*23});
        Call(0xa3d660,{},{(t.i>>3)&1,(t.i>>4)&1,(t.i>>5)&1});
    }
    bool Beat() { return Call(0xa3c430)&255; }
    bool Locked() { return Call(0xa3bf50)&255; }
    void Trace() {
        for (auto* vm:{&user,&game}) {
            blueprint32::Run(*vm,"result=result..':'..GetCurrentUIState()");
            std::printf(" <%s>",blueprint32::Result(*vm).c_str());
            Check(!vm->Top());
        }
        std::puts("");
    }
};
} // namespace uistate
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    int result=uistate::Cases<uistate::Original>(argc,argv);
    console32::FinishCommands();
    return result;
}
