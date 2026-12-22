#include "cd3d_probe.h"
#include "display_fixture.h"
#include "statvalues.h"
#include "console.h"
#include "classic_locale.h"
#include "../cd3dlife_fixture.h"

namespace device_test {
using display32::Context32;
using display32::Head32;
static U& At(U addr) { return *reinterpret_cast<U*>(addr); }
static uint8_t& Byte(U addr) { return *reinterpret_cast<uint8_t*>(addr); }
static constexpr U owner=0x18f9760;
static U Invoke(U slot,std::initializer_list<U> args={}) {
    return Call(At(At(owner)+slot),{0,owner},args);
}
static Ref& Held(U offset) { return *reinterpret_cast<Ref*>(owner+offset); }
static U clientTable[0x21c/4], resourceTable[0x4c/4], observerTable[1];
static U* client=clientTable;
static Context32 active{};
static Output output[2]{};

static void Populate(Context32& out,const DeviceContext& c) {
    out.Init(c.api);
    out.option08=c.option08;
    out.adapter=c.adapter;
    out.vsync=c.vsync;
    out.supportsInstancing=c.supportsInstancing;
    out.supportsFloat16=c.supportsFloat16;
    out.vertexProfile=c.vertexProfile;
    out.pixelProfile=c.pixelProfile;
    out.maxPrimitiveCount=c.maxPrimitiveCount;
    out.maxVertexIndex=c.maxVertexIndex;
    out.heads.Allocate(c.HeadCount());
    for (unsigned i=0; i<c.HeadCount(); ++i) {
        auto& h=out.heads.first[i];
        h.Init(c.GetHead(i));
        h.Extra(c.GetHead(i));
    }
}
static Context32* __thiscall Config(void*) { return &active; }
static Output* __thiscall HeadOutput(void*,U i) { Trace('H',i); return output+i; }
static void __thiscall BackendReset(void*,Context32* cfg) {
    TraceReset(*cfg,cfg==&active);
    Trace('x',resources[1].count,resources[2].count,resources[3].count,resources[4].count);
    if (cfg!=&active) active.Copy(*cfg);
}
static U __thiscall Test(void*) { Trace('?',status); return status; }
static void __thiscall Present(void*,U flags) { Trace('P',flags); }
static void __thiscall Destroy(void*,U flags) {
    Check(flags==1);
    Trace('D',Byte(owner+0x15),Id(Held(0x288)));
    active.Destroy();
    for (U i=1; i<=4; ++i) --resources[i].count;
}
static Ref* __thiscall CreateColor(void*,Ref* out,U* cfg) {
    Trace('G',cfg[1],cfg[2],cfg[3],cfg[4]&255,cfg[7]);
    *out=failFactory ? Ref{} : Retain({labels+5,resources+5});
    return out;
}
static Ref* __thiscall CreateDepth(void*,Ref* out,U* cfg) {
    Trace('g',cfg[1],cfg[2],cfg[3],cfg[4]&255,cfg[7],cfg[8]);
    *out=failFactory ? Ref{} : Retain({labels+6,resources+6});
    return out;
}
static void __thiscall Request(void*,bool a,U b) { Trace('F',a,b); }
static void __thiscall Created(void*,bool initial) { Trace('c',initial,Byte(owner+0x15)); }
static void __thiscall Lost(void*,bool final) { Trace('l',final,Byte(owner+0x15)); }
static void __thiscall Render(void*) { Trace('R'); }
static void* __thiscall MakeShaders(stats32::Text* name,void* p) {
    ShaderPath(name->c_str());
    return p;
}
static void __stdcall LoadShaders(void* p) { Trace('L',P(p)==Invoke(0x3c)); }
static void __stdcall FreeShaders(void*) { Trace('z'); }
extern "C" void __cdecl CaptureFilter(U level) { Trace('A',level); }
static __attribute__((naked)) void Filtering() {
    __asm__("pushl %eax; call _CaptureFilter; addl $4,%esp; ret $4");
}
static U __stdcall NewPool(U addr) {
    Check(addr==owner+0x24);
    At(addr)=P(resourceTable);
    return addr;
}
static void __stdcall FreePool(U addr) { Check(addr==owner+0x24); }
static void __stdcall Restore(U addr,U init) {
    Check(addr==owner+0x24);
    Trace('U',init,At(addr+0x38)==owner);
}
static void __stdcall Lose(U addr) { Check(addr==owner+0x24); Trace('u'); }
static void Shutdown() { Trace('X'); }
static void ResetCache() { Trace('K'); }
static BOOL WINAPI RestoreWindow(HWND h,int value) { Trace('W',P(h),value); return TRUE; }
static float* __thiscall GetSize(void*,float* out) {
    out[0]=texWidth;
    out[1]=texHeight;
    out[2]=0;
    return out;
}
template<bool Alternate> static Ref* __thiscall NewTexture(void*,Ref* out,U x,U y,U format) {
    Trace('N',x,y,format,Alternate);
    *out=Retain(SheetRef(9));
    return out;
}

struct Node { Node* prev; Node* next; };
struct Listener { U* vt; Node link; U id; };
static Listener listeners[4];
static void Remove(U i) { Call(0x433ef0,{P(&listeners[i].link)}); }
static void Subscribe(U i) {
    auto* head=reinterpret_cast<Node*>(owner+4);
    auto& link=listeners[i].link;
    Remove(i);
    link={head->prev,head};
    head->prev=link.prev->next=&link;
}
static void __thiscall Event(Listener* self,U* e) {
    U id=self->id;
    ListenerEvent(id,e[0],e[1]&255,Byte(owner+0x15),Byte(owner+0x1d));
    if (!mutate) return;
    if (!id && !e[0] && (e[1]&255)) { Remove(1); Subscribe(3); }
    if (id==2 && e[0]==1) Remove(2);
}
static int __cdecl AtExit(U fn) { Check(fn==0x1099a10); return 0; }
static void Options() {
    Trace('a',Byte(owner+0x15),Byte(owner+0x14),Byte(owner+0x1c),Byte(owner+0x1d),
          Byte(owner+0x1e),Byte(owner+0x1f),Byte(owner+0x20));
}
template<class Fn> static void Hook(U addr,Fn fn) { HookJump(addr,reinterpret_cast<void*>(fn)); }
static void Setup() {
    console32::SetupCommands();
    Prepare();
    Initialize();
    Hook(0xf05a6b,&_stricmp);
    Hook(0xeff37c,stats32::HostAtoi);
    Hook(0x445390,Restore);
    Hook(0x4454d0,Lose);
    Hook(0x4456f0,Shutdown);
    Hook(0x4bf7c0,ResetCache);
    Hook(0x45fd90,MakeShaders);
    Hook(0x461de0,LoadShaders);
    Hook(0x460510,FreeShaders);
    Hook(0x461c20,Filtering);
    Hook(0x444fb0,NewPool);
    Hook(0x445280,FreePool);
    SetImport(0x10c58e0,reinterpret_cast<void*>(RestoreWindow));
    slots[0]=Address(Destroy);
    slots[0x08/4]=Address(Config);
    slots[0x1c/4]=Address(HeadOutput);
    slots[0x2c/4]=Address(CreateColor);
    slots[0x34/4]=Address(CreateDepth);
    slots[0x70/4]=Address(BackendReset);
    slots[0x74/4]=Address(Test);
    slots[0x88/4]=Address(Present);
    resourceTable[0x44/4]=Address(NewTexture<false>);
    resourceTable[0x48/4]=Address(NewTexture<true>);
    clientTable[0xf0/4]=Address(Request);
    clientTable[0x20c/4]=Address(Created);
    clientTable[0x210/4]=Address(Render);
    clientTable[0x218/4]=Address(Lost);
    observerTable[0]=Address(Event);
    sheetSlots[1]=Address(GetSize);
    for (U i=0; i<13; ++i) {
        Call(0x1063910+0x40*i);
        auto* cmd=console32::FindCommand(declarations[i]);
        Check(cmd && P(cmd)==0x15278f8+16*i);
        std::printf("%s %s\n",cmd->name,cmd->help);
    }
    Hook(0xefdfec,AtExit);
    CheckVariables(console32::ExecuteCommand,[](U i) {
        constexpr U flags[]{0x18ca46a,0x18ca46b,0x18ca474,0x18ca475,0x18ca476};
        U address=i<6?0x15277f8+i*4:flags[i-6];
        Check(At(0x1527904+i*16)==address);
        return i<6?At(address):U(Byte(address));
    });
    for (U i=0; i<4; ++i) {
        Byte(0x18ca46b)=bool(i&1);
        Byte(0x18ca475)=bool(i&2);
        Check(Call(0x433d30)==owner);
        Options();
        Call(0x433f10);
        auto* link=&listeners[i].link;
        listeners[i]={observerTable,{link,link},i};
    }
    Check(Call(0x4332a0)==owner && Call(0x4332a0)==owner);
    Options();
    Check(Invoke(0x38)==owner+0x24 && !Invoke(0x3c) && !Invoke(0x10));
    Check(At(owner+4)==owner+4 && At(owner+8)==owner+4);
}
static void Start(const DeviceContext& c,bool hardware,bool software) {
    Populate(active,c);
    for (U i=0; i<2; ++i) {
        output[i].vt=0x133f82c;
        output[i].colors[0]=Retain({labels+1+i,resources+1+i});
        output[i].depth=Retain({labels+3+i,resources+3+i});
    }
    At(0x18f3238)=P(renderer);
    Call(0x4340e0,{0,0,0,0,0,owner});
    for (U i=0; i<3; ++i) Subscribe(i);
    Byte(0x151ffa5)=hardware;
    At(0x16875a0)=software?2:1;
    At(0x16875a4)=P(args);
    Check(Invoke(0x0c,{P(&client)})&255);
    Check(Invoke(0x10)==P(&client) && At(Invoke(0x38)+0x38)==owner && Invoke(0x3c));
    Check(Invoke(0x14)&255);
    Trace('f',At(0x15277fc),At(0x1527804),Byte(0x151ffa5));
}
static U TargetId(void* ptr,U offset) {
    return ptr ? Id(*reinterpret_cast<Ref*>(P(ptr)+offset)) : 0;
}
static void Inspect() {
    for (U i=0; i<4; ++i) {
        U offset=i<2 ? 0x238+i*8 : (i==2 ? 0x268 : 0x258);
        auto* color=Held(offset).ptr;
        auto* depth=Held(offset+(i<2 ? 16 : 8)).ptr;
        Trace('i',bool(color),bool(depth),TargetId(color,0x30),TargetId(depth,0x34));
        if (color && depth) {
            Check(At(P(color)+0xc)==(i==2 ? 0u : owner) && At(P(depth)+0xc)==At(P(color)+0xc));
            Check(Byte(P(color)+0x20) && !Byte(P(depth)+0x20) && At(P(depth)+0x2c)==1);
        }
    }
}
static void Targets() {
    U color=U(Call(0xefe00e,{},{0x38}));
    U depth=U(Call(0xefe00e,{},{0x3c}));
    auto a=Retain({labels+3,resources+3});
    auto b=Retain({labels+4,resources+4});
    Check(Call(0x443c20,{0,0,0,0,color},{owner,P(a.ptr),P(a.control)})==color);
    Check(Call(0x443f00,{0,0,0,0,depth},{owner,P(b.ptr),P(b.control)})==depth);
    U head[2]{depth+4,color+4};
    At(color+4)=P(head);
    At(color+8)=depth+4;
    At(depth+4)=color+4;
    At(depth+8)=P(head);
    U c=Call(0x443d50,{0,0,0,0,0,color})&255;
    U z=Call(0x444040,{0,0,0,0,0,depth})&255;
    Ref cr{},dr{};
    Call(0x443e50,{0,color},{P(&cr)});
    Call(0x444170,{0,depth},{P(&dr)});
    Trace('b',c,z,Id(cr),Id(dr));
    Drop(cr,0x432ea0);
    Drop(dr,0x432f70);
    Byte(color+0x20)=0;
    At(color+0x2c)=42;
    Byte(depth+0x20)=1;
    At(depth+0x2c)=42;
    At(color+0x24)=At(depth+0x24)=5;
    c=Call(0x443e10,{color},{0,127,255,63})&255;
    z=Call(0x444130,{depth},{0,511,1023,3})&255;
    Trace('q',c,z,TargetId(reinterpret_cast<void*>(color),0x30),
          TargetId(reinterpret_cast<void*>(depth),0x34));
    Check(!At(color+12) && !At(depth+12) && At(color+0x24)==5 && At(depth+0x24)==5);
    Call(0x443e00,{color});
    Call(0x444120,{depth});
    Check(!At(color+0x30) && !At(depth+0x34));
    Call(0x444160,{0,depth});
    Call(0x443e80,{0,color});
    Check(head[0]==P(head) && head[1]==P(head));
}
static void Cursor() {
    auto t=Retain(SheetRef(7));
    Check(Invoke(0x28,{U(-73),54,P(t.ptr),P(t.control)})&255);
}
static void Clone(U format,bool alternate) {
    auto source=Retain(SheetRef(7));
    Ref result{};
    Check(Invoke(0x40,{P(&result),P(source.ptr),P(source.control),format,alternate})==P(&result));
    Check(source.control->count==1 && result.control->count==2);
    Drop(result,0x432e60);
}
static void Select(U count) {
    if (count) {
        Invoke(0x78,{owner+0x238+8*(count-1)});
        Invoke(0x7c,{owner+0x248+8*(count-1)});
    }
}
static void Frame(U mode,bool blank,bool in) {
    status=mode;
    Invoke(0xe8,{blank});
    Byte(owner+0x20)=in;
    Call(0x4340e0,{0,0,0,0,0,owner});
    auto* item=stats32::Lookup(stats32::Get(),"Render_PresentCount",false);
    Trace('v',Byte(owner+0x15),Byte(owner+0x20),item ? U(item->mValue) : ~0u);
}
static void ResetCurrent() { Check(Invoke(0xb8)&255); }
static void ResetTo(const DeviceContext& c) {
    Context32 next{};
    Populate(next,c);
    Check(Invoke(0xbc,{P(&next)})&255);
    next.Destroy();
}
static void Samples(U packed) {
    Context32 copy{};
    Check(Call(0x433190,{P(&active),0,0,0,P(&copy)})==P(&copy));
    Check(copy.heads.size()==active.heads.size() && (!copy.heads.size() || copy.heads.first!=active.heads.first));
    Call(0x433270,{0,P(&copy)},{0});
    Check(!copy.heads.first);
    Invoke(0xb4,{packed});
}
static void Command(U i,const std::string& argument,U n) {
    stats32::Text words[3]{};
    stats32::Init(words[0],declarations[i]);
    stats32::Init(words[1],argument.c_str());
    stats32::Init(words[2],"extra");
    stats32::Vector<stats32::Text> v{0,words,words+n,words+3};
    Call(console32::FindCommand(declarations[i])->value,{},{P(&v)});
    for (auto& word: words) Call(0x4034a0,{0,P(&word)});
}
static void Stop() {
    Invoke(0xc0);
    Call(0x4340e0,{0,0,0,0,0,owner});
    Check(!Byte(owner+0x15) && !At(0x18f3238));
    for (U i=0; i<4; ++i) Remove(i);
    Ref empty{};
    Invoke(0x78,{P(&empty)});
    Invoke(0x7c,{P(&empty)});
    for (U i=1; i<=9; ++i) Trace('j',resources[i].count);
}
static void Complete() {
    Subscribe(0);
    Subscribe(1);
    Call(0x433e90);
    Check(At(owner+4)==owner+4 && At(owner+8)==owner+4);
    Remove(0);
    Remove(1);
    Call(0x433f10);
    for (U i=1; i<=9; ++i) Check(resources[i].count==1 && objects[i].count==1);
    for (U i=13;i--;) {
        Call(0x10997a0+0x30*i);
        Check(!console32::FindCommand(declarations[i]));
    }
    console32::FinishCommands();
}
} // namespace device_test
#include "../cd3dlife_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return device_test::Run(argc>1 ? std::atoi(argv[1]) : 2048);
}
