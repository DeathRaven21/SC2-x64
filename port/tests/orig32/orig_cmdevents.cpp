#include "script_task.h"
#include "entity_catch.h"
#include "../cmdevents_fixture.h"

namespace cmdevents {
using bvser32::Word;
static U object;
static int __cdecl Drop(U) {
    Require(object!=0);
    Call(0x4fb400,{},{object});
    object=0;
    return 0;
}
struct Original {
    script32::State state;
    U self[13]{};
    Original() {
        U binding=Word(0x1528288);
        U callback[7]={Word(binding),P("DropNative"),Word(binding+8),P(""),0,
                       P(reinterpret_cast<void*>(Drop)),0};
        Call(Word(callback[0]),{0,P(callback)},{P(state.wrapper)});
        Require(!state.Run(setup));
        object=P(self);
        Call(0x4fb060,{},{object});
        scripttask32::Attach(state,object,"current");
        Require(!state.Top());
        Call(0xecf870,{},{state.Get(),P("marker")});
    }
    void Jump(const char* name,bool flag) { Call(0x6e6b40,{},{object,P(name),P(&flag)}); }
    void Fire(const char* name) { Call(0x6381f0,{},{object,P(name)}); }
    void Change(const char* name,const char* value,const char* previous) {
        Call(0x766990,{},{object,P(name),P(&value),P(&previous)});
    }
    void Trace() {
        Require(!object && state.Top()==1);
        U L=state.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,2});
    }
};
} // namespace cmdevents

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    entitycatch32::CheckHandler(0x1451e0c,0x6383e4,0x6383b0);
    entitycatch32::CheckHandler(0x1450dcc,0x766b94,0x766b5c);
    entitycatch32::CheckHandler(0x14512e4,0x6e6d44,0x6e6d0c,-24);
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (unsigned f:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0}) Call(f);
    int result=cmdevents::Cases<cmdevents::Original>(argc,argv);
    for (unsigned f:{0x109bca0,0x109bc40,0x109bbb0}) Call(f);
    return result;
}
