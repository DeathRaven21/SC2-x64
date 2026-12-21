#include "script_state.h"
#include "bvser.h"
#include "taskcounts.h"
#include "../scriptobj_fixture.h"

namespace scriptobj {
using bvser32::Word;
using bvser32::Slot;
struct Value {
    U state,tag,payload,next,prev;
};
static_assert(sizeof(Value)==20);
struct Results {
    Value *start,*end,*capacity,*original;
    Value items[2]{};
    Results() : start(items),end(items),capacity(items+2),original(items) {}
    ~Results() { Call(0x4fbef0,{0,0,0,0,P(this)}); }
};
static U binding;
static U* active;

struct Original {
    script32::State vm;
    U state=vm.Get();
    Results results;
    Value args[5]{};
    U self{},weak[2]{};
    int Count() const { return taskcounts32::Count(0x4fbff0); }
    int Top() const { return vm.Top(); }
    void Pop() const { Call(0x426690,{},{state,1}); }
    void Global(Value& value,const char* name) {
        Call(0x46f8c0,{},{state,P(name)});
        Call(0x46f450,{0,P(&value)},{P(vm.wrapper),U(-1)});
        Pop();
    }
    static int __cdecl Drop(U) {
        Call(Slot(*active,2),{0,*active},{1});
        *active=0;
        return 0;
    }
    void VectorTests() {
        Results v;
        for (U i=0;i<2;++i) Call(0x4fbf60,{P(args+i),0,0,0,P(&v)});
        Call(0x4fc0e0,{P(&v)},{P(v.start+1),P(args+2),P(args+4)});
        Check(Call(0x4fc0c0,{P(&v)})==4 && Call(0x4fc340,{P(&v)})==4);
        Call(0x4fbf60,{P(args+4),0,0,0,P(&v)});
        Call(0x4fc0e0,{P(&v)},{P(v.start+1),P(args),P(args+1)});
        Call(0x4fc0e0,{P(&v)},{P(v.end-1),P(args+1),P(args+3)});
        Check(v.end-v.start==8);
        for (auto* val=v.start;val!=v.end;++val) Print(*val);
        Value tmp{};
        Call(0x4268a0,{0,P(&tmp)},{P(args)});
        Call(0x4fc2e0,{0,0,0,0,P(&tmp)},{0});
        Check(!tmp.state);
    }
    Original() {
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        U callback[7]={Word(binding),P("DropNative"),Word(binding+8),P(""),0,
                       P(reinterpret_cast<void*>(Drop)),0};
        Call(Slot(P(callback),0),{0,P(callback)},{P(vm.wrapper)});
        active=&self;
        Check(!vm.Run(setup));
        for (U i=0;i<5;++i) Global(args[i],keys[i]);
        Check(!Count() && !Top());
        VectorTests();
    }
    ~Original() {
        for (auto& a:args) Call(0x41f710,{0,P(&a)});
    }
    void Begin(U n,const char* kind) {
        self=Call(0xefe00e,{},{0x34});
        Value prototype{},missing{};
        if (n%7==2) {
            Call(0x4fb060,{},{self});
            auto init=[&](const Value& p) {
                Call(0x4fb1d0,{},{self,P(&p),P(&missing),P(&missing),P(&missing)});
                Check(!Word(self+0x20));
            };
            init(missing);
            Global(prototype,"Throws");
            init(prototype);
            Call(0x41f710,{0,P(&prototype)});
            Global(prototype,"Nothing");
            init(prototype);
            Call(0x41f710,{0,P(&prototype)});
            Global(prototype,"Instance");
            Call(0x4fb3a0,{P(&prototype),self});
        } else {
            Global(prototype,kind);
            if (n%2) Call(0x4fb060,{},{self});
            Call(n%2 ? 0x4fb1d0 : 0x4fb100,{},
                 {self,P(&prototype),P(args),n%3==0 ? P(&missing) : P(args+1),P(args+2)});
        }
        Call(0x41f710,{0,P(&prototype)});
        Call(0x4fbea0,{P(weak),self});
        Check(weak[0]==self+4 && Word(self+4)==P(weak));
        U text[7]{};
        Call(Slot(self,3),{0,self},{P(text)});
        Check(text[5]==25 && !std::memcmp(reinterpret_cast<void*>(text[1]),"CScriptObject at ",17));
        Call(0x4034a0,{0,P(text)});
        Call(0xecf870,{},{state,P("current")});
        Call(0x4267e0,{0,self+0x20});
        Call(0x4709a0,{},{state,U(-10002)});
    }
    void Status() {
        Call(0x46f8c0,{},{state,P("Status")});
        Check(!Call(0xececf0,{},{state,0,1,0}));
        std::printf("%s ",reinterpret_cast<const char*>(Call(0x41b060,{},{state,U(-1)})));
        Pop();
    }
    void Print(const Value& value) {
        std::printf("%s ",value.tag ? reinterpret_cast<const char*>(Call(0xecd2d0,{0,P(&value)})) : "-");
    }
    void Get(const char* name) {
        Value out{};
        Call(0x4fb540,{0,self,0,0,0,P(&out)},{P(name)});
        Print(out);
        Call(0x41f710,{0,P(&out)});
    }
    void Execute(const char* name,U n,bool gap) {
        // Supply by-value copies with a separate preceding link for their
        // inline destructors. The root references in args stay registered.
        Value parent[5]{};
        U parameters[27]{P(name),P(&results)};
        for (U i=0;i<n;++i) if (!(gap && i==1)) {
            auto v=args[i];
            v.next=0;
            v.prev=P(parent+i);
            std::memcpy(parameters+2+i*5,&v,sizeof(v));
        }
        Regs regs{0,self};
        call_orig(0x4fb630,&regs,parameters,27);
        std::printf("%d/%u ",int(regs.eax&255),unsigned(results.end-results.start));
        for (auto* v=results.start;v!=results.end;++v) Print(*v);
    }
    void End(U n) {
        if (!self) Check(n%3==1);
        else if (n%2) Call(Slot(self,2),{0,self},{1});
        else {
            Call(0x4fb400,{},{self});
            Call(0xbbc8a0,{},{self});
        }
        Check(!weak[0] && !weak[1]);
    }
};

static void Setup() {
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (U fn:{0xb5ec70u,0xb5edb0u,0x1066240u,0x10662a0u,0x10662b0u}) Call(fn);
    binding=Word(0x1528288);
    Check(binding==0x18cde58 && !Word(binding+24));
    Check(!std::strcmp(reinterpret_cast<const char*>(Word(binding+4)),"IsDestroyed"));
    Check(!std::strcmp(reinterpret_cast<const char*>(Word(binding+12)),"Has the c++ object been destroyed?"));
    Check(Call(0x4fbe80)==0x18cdde0 && Word(0x18cdde8)==0x34);
    Check(Word(0x1577cc8)==1);
    Check(Call(0x4fc850)==0x1577cc4 && Word(0x1577cc8)==2);
    U count{};
    Call(0x4fbe40,{},{P(&count)});
    Check(taskcounts32::Count(0x4fbff0)==1);
    Call(0x4fbe60);
}
} // namespace scriptobj

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scriptobj::Setup();
    int code=scriptobj::Run<scriptobj::Original>(argc>1 ? std::atoi(argv[1]) : 256);
    Call(0x109bca0);
    Call(0x109bc40);
    Call(0x109bbb0);
    return code;
}
