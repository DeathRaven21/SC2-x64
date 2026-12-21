#include "script_task.h"
#include "../luataskser_fixture.h"

namespace luataskser {
using namespace bvser32;
using scripttask32::Stage;
static U luaTask,stageType,eventType,luaType;

struct Original {
    script32::State state;
    U L=state.Get();
    U root[2]{P(state.wrapper),Lookup(0x1530854)};
    Stage stage;
    U stageRef[2]{P(&stage),stageType};
    U event[17]{};
    Original() {
        state.wrapper[5]=P(&stage);
        for (U b=Word(0x1528288);b;b=Word(b+16)) Call(Slot(b,0),{0,b},{P(state.wrapper)});
        Call(0x4fd5e0,{},{P(event)});
        Run(init);
        scripttask32::Attach(state,P(event+4),"event");
        Run(bind);
    }
    ~Original() {
        Call(0x4fd680,{},{P(event)});
        state.wrapper[5]=0;
    }
    void Run(const std::string& code) {
        if (!state.Run(code.c_str()) && !state.Top()) return;
        auto* msg=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        std::fprintf(stderr,"luataskser: %s\n",msg?msg:"top");
        std::abort();
    }
    void Tick() { stage.Tick(); }
    void Set() { Call(0x406b10,{},{P(event),1}); }
    static void Counts() {
        for (U fn:{0x4ff250,0x4ff320,0x4ff410,0x409980,0x409ab0,0x4fbff0}) Check(!taskcounts32::Count(fn));
    }
    void Empty() {
        Check(stage.data[0]==P(stage.data) && stage.data[2]==P(stage.data+2));
    }
    void CheckStack(unsigned mode) {
        U head=stage.Head(mode!=0),th=Word(head+4);
        Check(th!=head && Word(th+4)==head);
        U top=Word(th+16);
        if (mode==2) {
            Check(Word(top)==0x1348b28 && Word(top+0x1c)==event[3]+8);
            top=Word(top+16);
        }
        Check(Word(top)==0x1348aac && Word(top+32)==(mode?0:2));
        U wrapper=Word(top+28);
        Check(Word(wrapper+20)==top);
        Call(0x46f8c0,{},{L,P("task")});
        Check(Call(0x5008a0,{},{L,U(-1)})==Word(wrapper+28));
        Call(0x426690,{},{L,1});
    }
    void Save(FILE* f) {
        Writer a(f);
        for (auto* ref:{root,stageRef}) Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
        a.Write(stageType,&stage);
        a.Write(eventType,event);
        U alias[5]{};
        Call(0x46f8c0,{},{L,P("task")});
        Call(0x46f450,{0,P(alias)},{P(state.wrapper),U(-1)});
        Call(0x426690,{},{L,1});
        a.Write(luaType,alias);
        Call(0x41f710,{0,P(alias)});
        U extra[8]{},owner[2]{};
        Call(0x500960,{0,P(state.wrapper)},{P(extra)});
        Call(0x500670,{P(owner),P(extra)},{P(&a)});
        Call(0x46f760,{},{P(extra)});
        Check(!state.Top());
    }
    void Load(FILE* f) {
        Reader a(f);
        for (auto* ref:{root,stageRef}) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
        a.Read(stageType,&stage);
        a.Read(eventType,event);
        U alias[5]{};
        a.Read(luaType,alias);
        Call(0xecf870,{},{L,P("task")});
        Call(0x4267e0,{0,P(alias)});
        Call(0x4709a0,{},{L,U(-10002)});
        Call(0x41f710,{0,P(alias)});
        U extra{},owner[2]{};
        Call(0x5005c0,{P(owner),0,0,0,0,P(&a)},{P(&extra)});
        Check(extra && Word(extra+28) && !state.Top());
        Call(0x4e4430,{0,0,0,0,extra});
    }
};

static void Setup() {
    scripttask32::Setup();
    for (U fn:{0x10659f0,0x1065a10,0x1065a40,0x1065a80,0x1065ac0,0x1065ae0,0x1065b10,0x1065b50,
               0x1065b90,0x1065bb0,0x1065be0,0x1065c20,0x1065c60,0x1065c80,0x1065cb0,0x1065cf0,
               0x10662e0,0x1066300,0x1066340,0x1066380,0x1066390,0x10664a0,0x10664b0,0x10664c0,
               0x10664d0,0xb661b0}) Call(fn);
    luaTask=Lookup(0x15315b0);
    stageType=Lookup(0x151d28c);
    eventType=Lookup(0x15315cc);
    luaType=Lookup(0x1530834);
    Check(Call(0x4ff4e0)==luaTask && Word(luaTask+8)==0x28);
    U layout[25]{};
    Call(0x4fdb00,{0,P(layout)},{0});
    Call(0xb5cb00,{0,P(layout)});
    Call(0x4fdba0,{P(layout)});
    Call(0x4fdb60,{0,0,0,0,P(layout)});
    for (U fn:{0x4fdbb0,0x4fdbe0,0x4fefe0,0x4fdc10,0x4fdcf0,0x4fdd20,0x4ff040,0x4fdd50}) Call(fn);
    script32::State state;
    U result[]{0,0,0,0,0,1},ref[2]{};
    Call(0x4ff6b0,{0,0,0,0,P(result)});
    Check(result[0] && result[1]==luaTask && result[4]==1 && result[5]==1);
    Call(0x4ff6c0,{result[0],0,0,0,P(ref)});
    Check(ref[0]==result[0] && ref[1]==luaTask);
    U child=Call(0xefe00e,{},{32});
    Call(0x500960,{0,P(state.wrapper)},{child});
    Word(result[0]+28)=child;
    Call(Word(luaTask+0x50),{},{result[0]});
    Original::Counts();
}
} // namespace luataskser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    luataskser::Setup();
    int status=luataskser::Run<luataskser::Original>(argc>1 ? std::atoi(argv[1]) : 128,"luataskser32.tmp");
    for (uint32_t fn:{0x109bd80,0x109bd50,0x109bcf0}) Call(fn);
    scripttask32::Finish();
    return status;
}
