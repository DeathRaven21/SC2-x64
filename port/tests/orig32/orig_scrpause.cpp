#include "script_state.h"
#include "scr_break.h"
#include "../scr_pause_fixture.h"

namespace scr { inline void Print(const std::string& s) { std::puts(s.c_str()); } }

namespace scrpause {
static U& W(U p) { return *reinterpret_cast<U*>(p); }
template<class T> static void* Fn(T p) { return reinterpret_cast<void*>(p); }
static U __stdcall Thread() { return current->thread; }
static U __stdcall Create(U attrs,U manual,U signaled,U name) {
    Check(!attrs && !manual && !signaled && !name);
    return Created();
}
static U __stdcall Close(U h) { Closed(h);return 1; }
static U __stdcall Wait(U h,U delay) { return Waited(h,delay)?0:258; }
static U __stdcall TestClose(U h) { Check(h==0x2810);return 1; }
static U __stdcall Signal(U h) { Signaled(h);return 1; }
static U __thiscall AppPending(U) { return Pending(); }
static void __thiscall AppDispatch(U) { Dispatch(); }
static U __thiscall AppIdle(U) { return Idle(); }
static void __thiscall Post(U,U event) {
    Check(W(event)==0x134722c && !W(event+0x14));
    Check(Call(W(W(event)),{0,event})==0x14fda2c);
    U copy=Call(W(W(event)+16),{0,event});
    Check(W(copy)==W(event));
    auto* source=reinterpret_cast<scr::Text*>(copy+0x20);
    if (source->size>=16) Check(W(copy+0x24)!=W(event+0x24));
    Posted(int(W(copy+12)),scr::Read(*source),int(W(copy+0x3c)));
    Call(W(W(copy)+4),{0,copy},{1});
}
static U owners[types],app[1],slots[23],active;
static void Start() {
    {
        script32::State state;
        U prior=W(0x1528288);
        U def=Call(0x1065f60);
        Check(W(0x1528288)==def && W(def+16)==prior && !W(def+24));
        std::printf("%s\n%s\n",reinterpret_cast<const char*>(W(def+4)),reinterpret_cast<const char*>(W(def+12)));
        Call(W(W(def)),{0,def},{P(state.wrapper)});
        Check(!state.Run("assert(Trace(true)==nil and Trace(false)==nil and Trace()==nil and Trace(9)==nil)"));
        Check(!Call(0x4e87a0,{P(state.wrapper)}) && !state.Top());
    }
    for (U a:{0x1065f70u,0x1065f80u,0x1065f90u,0x1065fa0u,0x1065fb0u,
              0x1065fc0u,0x1065fd0u,0x1065fe0u,0x1066000u,0x1066010u,0x10660f0u}) Call(a);
    Check(W(0x18cdd28)==10000 && W(0x18cdcbc)==W(0x18cdccc) && W(0x18cdcc0)==W(0x18cdcc8));
    W(0x18ca4c0)=mainThread;
    app[0]=P(slots);
    slots[0x4c/4]=P(Fn(AppPending));
    slots[0x50/4]=P(Fn(AppDispatch));
    slots[0x58/4]=P(Fn(AppIdle));
    W(0x157841c)=P(app);
    SetImport(0x10c5588,Fn(Thread));
    SetImport(0x10c5570,Fn(Create));
    SetImport(0x10c55bc,Fn(TestClose));
    for (U ctor:{0x1347260u,0x134727cu}) {
        U local[5]{ctor,0x2810};
        Call(ctor==0x1347260u?0x4e8a60:0x4e8b90,{0,P(local)});
        Check(local[0]==0x1347244);
    }
    SetImport(0x10c55bc,Fn(Close));
    SetImport(0x10c55ac,Fn(Wait));
    SetImport(0x10c55b4,Fn(Signal));
    HookJump(0xcc65d0,Fn(Post));
    scr::Temp name("owned event source");
    U event[16]{},base[8]{};
    Call(0x4e87f0,{},{P(event),P(&name),9});
    Call(0x4e8870,{0,P(event)});
    Call(0x4e87e0,{0,P(base)});
}
static unsigned Size() { return W(0x18cdce0); }
static unsigned Steps() { return W(0x18cdcf4); }
static bool Stepping(U owner) {
    U head=W(0x18cdcf0),key=P(&owners[owner]);
    for (U n=W(head+4);n!=head;) {
        U v=W(n+12);
        if (v==key) return true;
        n=W(n+(v<key?8:0));
    }
    return false;
}
static void Pause(Frame& f) {
    // Minimal LuaPlus wrapper, with distinct coroutine and main wrapper
    // identities. No VM operation is invoked on these placeholders.
    U wrapper[8]{},global[76]{},mainState[32]{},state=P(global);
    mainState[31]=P(&owners[f.owner]);
    global[75]=P(mainState);
    wrapper[7]=P(&state);
    U outer=active;
    active=P(wrapper);
    scr::Temp path(f.source);
    Call(0x4ea210,{0,f.detail},{active,P(&path),U(f.line)});
    active=outer;
}
static void Resume(bool step) { Call(step?0x4e9c40:0x4e9da0); }
static void Inspect(const Frame& f) {
    U p=W(Call(0x4ea4a0));
    Check(W(p)==(f.thread==mainThread?0x1347260u:0x134727cu));
    Check(Call(W(W(p)+4),{0,p})==f.thread && Call(W(W(p)+8),{0,p})==active &&
          Call(W(W(p)+12),{0,p})==f.detail);
}
static void Finish() {
    Check(!Size());
    if (Steps()>4) {
        U head=W(0x18cdcf0),it=0,last=W(head+8);
        Call(0x4ec170,{0,0,0,0,P(&it)},{W(head+4),last});
        Check(it==last && Steps()>0);
    }
    for (U a:{0x109b9f0u,0x109b9d0u,0x109b9b0u,0x109b990u,0x109b960u}) Call(a);
    Check(!Steps() && !W(0x18cdcf0) && !W(0x18cdcdc));
}
} // namespace scrpause
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    return scrpause::Run(argc>1?unsigned(std::atoi(argv[1])):1024);
}
