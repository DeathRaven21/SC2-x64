#include "script_task.h"
#include "../luatasks_fixture.h"

namespace luatasks {
using bvser32::Word;
using bvser32::Slot;

// Invoke both original catch continuations with synthetic EBP locals.
// The standalone loader cannot unwind an MSVC frame through MinGW.
__declspec(naked) static void CatchFrame() {
    asm volatile("pushl %ebp\npushl %ebx\npushl %esi\npushl %edi\n"
                 "movl %eax,%ebp\ncall *%edx\n"
                 "popl %edi\npopl %esi\npopl %ebx\npopl %ebp\nret");
}
static int __cdecl Delay(U state) {
    return int(Call(0xed0360,{},{state,Call(0x41f670,{},{state})}));
}
struct Original {
    script32::State state;
    U L=state.Get();
    scripttask32::Stage stage;
    U event[17]{};
    U callback[7]{Word(0x18cde58),P("delay"),Word(0x18cde60),P(""),0,
                  P(reinterpret_cast<void*>(Delay)),0};
    Original() {
        state.wrapper[5]=P(&stage);
        for (U b=Word(0x1528288);b;b=Word(b+16)) Call(Slot(b,0),{0,b},{P(state.wrapper)});
        Call(Slot(P(callback),0),{0,P(callback)},{P(state.wrapper)});
        Call(0x4fd5e0,{},{P(event)});
    }
    ~Original() {
        Call(0x4fd680,{},{P(event)});
        state.wrapper[5]=0;
    }
    void Run(const std::string& code) {
        if (!state.Run(code.c_str()) && !state.Top()) return;
        auto* msg=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        std::fprintf(stderr,"luatasks: %s\n",msg?msg:"top");
        std::abort();
    }
    void Attach() { scripttask32::Attach(state,P(event+4),"event"); }
    void Values() {
        U holder{},slot{};
        Check(Call(0x500a60,{P(state.wrapper)})&255);
        U child=Call(0xefe00e,{},{32});
        Call(0x500960,{0,P(state.wrapper)},{child});
        Check(!(Call(0x500a60,{child})&255));
        U co=Word(child+28);
        Check(Call(0x500be0,{child})==co);
        Call(0x4fefa0,{P(&holder),child});
        slot=Call(0x4fefd0,{0,P(&holder)});
        Check(!holder && slot==child);
        for (U i=1;i<=8;++i) {
            Run("value=types["+std::to_string(i)+"]");
            Call(0x46f8c0,{},{L,P("value")});
            U value[5]{},out[2]{};
            Call(0x46f450,{0,P(value)},{P(state.wrapper),U(-1)});
            Call(0x500bf0,{0,P(value)},{P(out),co});
            Check(out[0]==child && out[1]==i);
            Call(0x426690,{},{L,1});
            Call(0x41f710,{0,P(value)});
        }
        for (int i=-9;i<=9;++i) {
            U arg[2]{child,U(i)};
            U type=Call(0x500ab0,{},{co,U(i)});
            Check(type==Call(0x500af0,{P(arg)}));
            U missing=Call(0x500b80,{},{co,U(i)});
            Check(missing==(Call(0x500ba0,{P(arg)})&255));
            U number=Call(0x500b30,{P(arg)})&255;
            U thread=Call(0x5008a0,{},{co,U(i)});
            std::printf("%d %d %u %u %d\n",i,int(type),missing,number,thread!=0);
        }
        Call(0x4fefb0,{P(&slot)});
        U frame[10]{},task[10]{};
        frame[1]=P(task);
        task[9]=P(frame+3);
        auto handler=P(reinterpret_cast<void*>(CatchFrame));
        Check(Call(handler,{P(frame+8),0,0x4fd9a2})==0x4fd935 && !task[9]);
        frame[2]=Call(0xefe00e,{},{32});
        Call(0x500960,{0,P(state.wrapper)},{frame[2]});
        frame[3]=0x01000000;
        frame[1]=0;
        Check(Call(handler,{P(frame+8),0,0x4fd9a2})==0x4fd935);
        Call(0x4fef60,{},{P(task)});
        Check(taskcounts32::Count(0x4ff320)==1);
        Call(0x4fef80);
    }
    void Tick() { stage.Tick(); }
    void Set() { Call(0x406b10,{},{P(event),1}); }
    static void Counts() {
        for (U fn:{0x4ff250,0x4ff320,0x4ff410,0x409980,0x409ab0,0x4fbff0}) Check(!taskcounts32::Count(fn));
    }
    void Show() {
        Check(!state.Top());
        Call(0x46f8c0,{},{L,P("marks")});
        std::printf(" %s:",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        for (bool wait:{false,true}) {
            U head=stage.Head(wait);
            unsigned count=0;
            for (U th=Word(head+4);th!=head;th=Word(th+4)) {
                Check(++count<8);
                std::printf("%c%d",wait?'w':'r',int(Word(th+20)));
                for (U task=Word(th+16);task;task=Word(task+16)) {
                    if (Word(task)==0x1348b28) std::printf("e");
                    else {
                        U wrapper=Word(task+28);
                        Check(Word(task)==0x1348aac && wrapper && Word(wrapper+20)==task);
                        std::printf("l%d",int(Word(task+32)));
                    }
                }
            }
        }
    }
};

static void Setup() {
    scripttask32::Setup();
    for (U fn:{0x10662e0,0x1066300,0x1066340,0x1066380,0x1066390,
               0x10664a0,0x10664b0,0x10664c0,0x10664d0,0xb661b0}) Call(fn);
    for (U b=Word(0x1528288);b && b!=0x18cde58;b=Word(b+16)) {
        Check(!Word(b+24));
        std::printf("%s %s\n",reinterpret_cast<const char*>(Word(b+4)),reinterpret_cast<const char*>(Word(b+12)));
    }
}
} // namespace luatasks

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    luatasks::Setup();
    int status=luatasks::Run<luatasks::Original>(argc>1 ? std::atoi(argv[1]) : 256);
    for (uint32_t fn:{0x109bd80,0x109bd50,0x109bcf0}) Call(fn);
    scripttask32::Finish();
    return status;
}
