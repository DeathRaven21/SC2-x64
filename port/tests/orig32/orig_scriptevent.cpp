#include "script_task.h"
#include "../scriptevent_fixture.h"

namespace scriptevent {
using namespace bvser32;
using scripttask32::Stage;
static U eventType,waitType,stageType,binding;

// Keep this argument rooted outside the callback so a Lua argument
// error can return through pcall without stranding a stack-based link.
static U wrapper,argument[5]{};
static int __cdecl Require(U) {
    Call(0x46f450,{0,P(argument)},{wrapper,1});
    Call(0x4ffa50,{0,0,0,0,0,P(argument)},{wrapper});
    return 0;
}
struct Original {
    script32::State state;
    U L=state.Get();
    U root[2]{P(state.wrapper),Lookup(0x1530854)};
    Stage stage;
    U event{};
    U callback[7]{Word(binding),P("requireEvent"),Word(binding+8),P(""),0,
                  P(reinterpret_cast<void*>(Require)),0};

    Original() {
        Call(Slot(binding,0),{0,binding},{P(state.wrapper)});
        Call(Slot(P(callback),0),{0,P(callback)},{P(state.wrapper)});
        Run(init);
        U ref[2]{},dynamic[2]{},base[2]{};
        Call(Word(eventType+0x48),{},{P(ref)});
        event=ref[0];
        Check(event && ref[1]==eventType && Word(event)==0x1348a60);
        U object=event+0x10;
        Check(Word(object)==0x1348a68 && Call(Slot(object,0),{0,object})==eventType);
        Call(Slot(object,1),{0,object},{P(dynamic)});
        Check(dynamic[0]==event && dynamic[1]==eventType);
        Call(0xb5ca20,{},{P(base),P(ref),Lookup(0x15310f0)});
        Check(base[0]==object);
        scripttask32::Attach(state,object,"current");
        Run(bind);
        for (U slot:{object+12,object+32}) {
            Check(Call(0x4ff940,{0,0,0,0,0,slot})==event);
            Check(Call(0x4ffa50,{0,0,0,0,0,slot},{P(state.wrapper)})==event);
        }
        U other[13]{};
        Call(0x4fb060,{},{P(other)});
        scripttask32::Attach(state,P(other),"other");
        Run("rejects({},'Expected a game object.')");
        Run("rejects(other,'Incorrect type of game object.')");
        Call(0x4fb400,{},{P(other)});
    }
    void Run(const std::string& code) {
        wrapper=P(state.wrapper);
        auto status=state.Run(code.c_str());
        if (argument[0]) Call(0x41f710,{0,P(argument)});
        if (!status && !state.Top()) return;
        auto* message=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        std::fprintf(stderr,"scriptevent: %s\n",message?message:"top");
        std::abort();
    }
    static void Counts() {
        for (U fn:{0x4ff250,0x4ff410,0x409980,0x409ab0,0x4fbff0}) Check(!taskcounts32::Count(fn));
    }
    void Start(unsigned n,bool signaled) {
        Call(0x406b10,{},{event,U(signaled)});
        for (unsigned i=0;i<n;++i) {
            U task=Call(0xefe00e,{},{0x38});
            Call(0x4fe650,{},{task,event+16+(i%2 ? 32u : 12u)});
            Check(stage.NewThread(task));
        }
    }
    void Verify(unsigned n,bool waiting,bool signaled) {
        Check(!state.Top() && (Word(event+4)&255)==U(signaled));
        U expected=stage.Head(waiting),other=stage.Head(!waiting);
        Check(Word(other+4)==other);
        U link=Word(event+12);
        unsigned seen=0;
        for (U th=Word(expected+4);th!=expected;th=Word(th+4)) {
            U task=Word(th+16);
            Check(task && Word(task)==0x1348b28 && (Word(th+24)&255)==U(waiting) && Word(th+12)==P(&stage));
            Check(Word(task+12)==th && (Word(task+20)&255) && !Word(task+16));
            Check(Call(0x4ff940,{0,0,0,0,0,task+0x24})==event);
            if (waiting) {
                Check(link!=event+8 && Word(task+0x1c)==link+8 && Word(link+12)==th+8);
                link=Word(link+4);
            } else Check(!Word(task+0x1c));
            Check(++seen<=n);
        }
        Check(link==event+8 && seen==n);
    }
    void Tick() { stage.Tick(); }
    void Set() { Call(0x406b10,{},{event,1}); }
    void Cancel() { stage.Destroy(); Check(Word(event+12)==event+8); }
    void Save(FILE* f) {
        Writer a(f);
        U stageRef[]{P(&stage),stageType};
        for (auto* ref:{root,stageRef}) Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
        a.Write(stageType,&stage);
        a.Write(eventType,reinterpret_cast<void*>(event));
    }
    void Load(FILE* f) {
        Reader a(f);
        U stageRef[]{P(&stage),stageType};
        for (auto* ref:{root,stageRef}) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
        a.Read(stageType,&stage);
        a.Read(eventType,reinterpret_cast<void*>(event));
        Call(0xecf870,{},{L,P("current")});
        Call(0x4267e0,{0,event+0x30});
        Call(0x4709a0,{},{L,U(-10002)});
    }
    void End(bool viaBase) {
        U previous[5]{},task[14]{};
        Call(0x4268a0,{0,P(previous)},{event+0x30});
        if (viaBase) Call(Slot(event+16,2),{0,event+16},{1});
        else Call(Word(eventType+0x50),{},{event});
        Check(!Call(0x4ff940,{0,0,0,0,0,P(previous)}));
        Call(0x4fe650,{},{P(task),P(previous)});
        Check(Call(Slot(P(task),1),{0,P(task)})==U(-1));
        Call(0x4fe700,{},{P(task)});
        Call(0x41f710,{0,P(previous)});
        Run("assert(IsDestroyed(current))");
        Run("rejects(current,'Game object has been destroyed')");
    }
};

static void Setup() {
    scripttask32::Setup();
    binding=Word(0x1528288);
    eventType=Lookup(0x15315cc);
    waitType=Lookup(0x15315ec);
    stageType=Lookup(0x151d28c);
    Check(Word(eventType+8)==0x44 && Word(waitType+8)==0x38 && Call(0x4fd580)==eventType);
    Check(Call(0x500800)==Lookup(0x151ce78));
    U place[17]{},ref[2]{},layout[25]{};
    Call(Word(eventType+0x54),{},{P(ref),P(place)});
    Check(ref[0]==P(place) && ref[1]==eventType);
    Call(Word(eventType+0x5c),{},{P(place)});
    Call(Word(eventType+0x54),{},{P(ref),0});
    Check(!ref[0] && ref[1]==eventType);
    Check(Call(0x4fef40)==eventType && Call(0x4ff500)==waitType);
    for (U fn:{0x4ff0a0,0x4ff3f0,0x4ff400}) Call(fn,{P(layout)});
    for (U i:{18,20,21,23}) Check(layout[i]==Word(eventType+4*i));
    for (U fn:{0x4fe2f0,0x4fe4f0}) Call(fn,{0,P(layout)},{0});
    for (U fn:{0x4fe390,0x4fe590}) {
        Call(0xb5cb00,{0,P(layout)});
        Call(fn,{P(layout)});
        Call(fn==0x4fe390 ? 0x4fe350 : 0x4fe550,{0,0,0,0,P(layout)});
    }
    for (U fn:{0x4fe3d0,0x4fe400,0x4ff0c0,0x4fe430,0x4fe830,0x4fe860,0x4ff190,
               0x4fe890,0x4fe970,0x4fe9a0,0x4ff1f0,0x4fe9d0}) Call(fn);
    Call(0x4fef00,{},{P(place)});
    Check(taskcounts32::Count(0x4ff250)==1);
    Call(0x4fef20);
    U link[2]{1,1};
    Call(0x4ff160,{P(link)});
    Check(!link[0] && !link[1]);
    Call(0x4ff170,{0,P(link)});
    Call(0x4ff120,{},{P(place)});
    Check(taskcounts32::Count(0x4ff410)==1);
    Call(0x4ff140);
    U tracked[]{0,0,0,0,0,1};
    Call(Word(waitType+0x18),{},{0,0,0,P(tracked)});
    Check(tracked[4]==1 && tracked[5]==1 && tracked[1]==waitType);
    Call(0x4ffa00,{tracked[0],0,0,0,P(ref)});
    Check(ref[0]==tracked[0] && ref[1]==waitType);
    Check(Call(Slot(ref[0],1),{0,ref[0]})==U(-1));
    Call(Word(waitType+0x50),{},{tracked[0]});
    Call(0x4ff9f0,{0,0,0,0,P(tracked)});
    Check(tracked[0] && tracked[1]==waitType);
    Call(Word(waitType+0x50),{},{tracked[0]});
    Original::Counts();
}
} // namespace scriptevent

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scriptevent::Setup();
    int result=scriptevent::Run<scriptevent::Original>(argc>1 ? std::atoi(argv[1]) : 256,"scriptevent32.tmp");
    scripttask32::Finish();
    return result;
}
