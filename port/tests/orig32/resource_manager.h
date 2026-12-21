#pragma once
#include "diskwatch_probe.h"
#include "bvser.h"
#include "calendar.h"
#include "../resource_trace.h"

namespace restest {
using bvser32::Word;
constexpr U manager=0x1937220;
static void Notify(const char* name) {
    watch32::SendEvent(reinterpret_cast<watch32::Listener*>(manager),name,3,0);
}
static void SetClock(uint64_t m) {
    millis=m;
    calendar32::fileTime=116444736000000000ULL+m*10000;
}
struct Counter {
    U* vtable;
    int strong,weak;
    Item* item;
    static void __thiscall Dispose(Counter* self) { delete self->item; self->item=nullptr; }
    static void __thiscall Destroy(Counter* self) { Check(!self->item); delete self; }
};
struct Shared { Item* ptr; Counter* owner; };
static Shared* Make(Shared* out,bool make) {
    static U slots[]={0,P(reinterpret_cast<void*>(Counter::Dispose)),
                        P(reinterpret_cast<void*>(Counter::Destroy))};
    *out={};
    if (make) {
        out->ptr=new Item;
        out->owner=new Counter{slots,1,1,out->ptr};
    }
    return out;
}
struct Value {
    Shared data{};
    Value()=default;
    Value(const Value&)=delete;
    ~Value() { Reset(); }
    void Reset() { Call(0x4d87c0,{P(&data)}); }
    unsigned Id() const { return data.ptr ? data.ptr->id : 0; }
};
struct Factory {
    U* slots;
    U type=0,pre=0,id;
    explicit Factory(U n) : id(n) {
        static U methods[]={P(reinterpret_cast<void*>(Init)),P(reinterpret_cast<void*>(Load)),
                            P(reinterpret_cast<void*>(Preload)),P(reinterpret_cast<void*>(Finalize))};
        slots=methods;
    }
    static void __thiscall Init(Factory* self) {
        std::printf(" I%u",self->id);
        self->type=self->id;
        self->pre=self->id+100;
    }
    static Shared* __thiscall Load(Factory* self,Shared* out,const char* path,U type) {
        return Make(out,Invoke('L',self->id,path,type));
    }
    static Shared* __thiscall Preload(Factory* self,Shared* out,const char* path,U type) {
        return Make(out,Invoke('P',self->id,path,type));
    }
    static Shared* __thiscall Finalize(Factory* self,Shared* out,const char* path,U type,Shared data,U pre) {
        Check(pre==self->pre);
        Make(out,Invoke('F',self->id,path,type,data.ptr->id));
        Call(0x429250,{0,P(data.owner)});
        return out;
    }
    void Bind() { Call(0x4d6570,{0,manager},{P(this)}); }
    void Unbind() { Call(0x4d6640,{0,0,0,0,manager},{P(this)}); }
};
struct Watch {
    U *slots,pad=0,*first,*last,*end,*original,small[2];
    unsigned id;
    Watch* detach=nullptr;
    explicit Watch(unsigned n) : id(n) {
        static U methods[]={P(reinterpret_cast<void*>(Changed))};
        slots=methods;
        first=last=original=small;
        end=small+2;
    }
    static void __thiscall Changed(Watch* self,const char* path) {
        std::printf(" W%u:%s",self->id,path);
        if (self->detach) self->detach->Reset();
    }
    void Reset() { Call(0x4d7d40,{manager,0,0,0,0,P(this)}); }
    ~Watch() { Reset(); }
};
static void Read(Value& out,const char* path,U type,Watch* watcher=nullptr) {
    out.Reset();
    Call(0x4d86c0,{0,0,0,0,P(&out.data)},{P(path),P(watcher),type});
    std::printf(" =%u",out.Id());
}
struct Ticket : Value {
    void Queue(const char* path,U type) {
        Reset();
        Call(0x4d8710,{0,0,0,0,P(&data)},{P(path),type});
    }
    void Report() {
        bool ready=Call(0x4d8590,{P(&data)})&255;
        if (!data.ptr) std::printf(" -%d",ready);
        else {
            auto* name=reinterpret_cast<watch32::Text*>(Call(0x4d8550,{P(&data)}));
            std::printf(" T%u:%s:%d",Call(0x4d8560,{P(&data)}),name->c_str(),ready);
        }
    }
    bool Same(Ticket& rhs) { return data.ptr==rhs.data.ptr; }
    void Finish(Value& out) {
        out.Reset();
        Call(0x4d8620,{P(&data),0,0,0,0,P(&out.data)});
        std::printf(" =%u",out.Id());
    }
};
static U __thiscall VirtualPath(void*,U out,const char* name,U info) {
    Check(!info);
    auto resolved=Resolve(name);
    return Call(0x4058a0,{0,out},{P(resolved.c_str())});
}
static void __cdecl Once(U,U) {}
// Run the original worker loop on this test thread. No real thread is
// created, and both forms of waiting return to the driver after one step.
static U __stdcall Event(U,U,U,U) { return 24; }
static U __stdcall Close(U handle) { Check(handle==24); return 1; }
static void* __cdecl Allocate(size_t n) { return std::malloc(n); }
static void __thiscall Thread(U* self,U flags) {
    Check(!flags && Word(self[2]+0x20)==0x4d7770 && Word(self[2]+0x28)==manager);
}
static void __thiscall DestroyThread(U* self) {
    Check(Word(self[2]+4)==1);
    Call(0x4dc810,{0,self[2]},{1});
}
static void __thiscall Name(const char* label) { Check(!std::strcmp(label,"Prefetcher thread.")); }
static void __thiscall NoThread(void*) {}
static U __stdcall ThreadId() { return 42; }
static U __stdcall Priority(U thread,int priority) { Check(thread==42 && priority==-15); return 1; }
static U __cdecl SleepUntil(U handle,U,U,U,U,U,U,int64_t time) {
    if (handle==~U(0)) std::printf(" S%lld",static_cast<long long>(time));
    else std::printf(" %c",handle==manager+0xa4 ? 'I' : 'A');
    Word(manager+0x5c)=0;
    return 0;
}
static U* __thiscall Wait(void* condition,U* result) {
    static U entry[5]{};
    entry[0]=P(condition);
    entry[2]=1;
    entry[4]=2;
    *result=P(entry);
    return result;
}
static void Step() {
    auto thread=Word(manager+0xec);
    if (thread) Call(0x4dc520,{0,Word(thread+8)});
    else Call(0x4d7770,{0,manager});
    Word(manager+0x5c)=1;
}
static void Settings(bool enabled,float delay,int after) {
    Word(0x1527770)=enabled;
    std::memcpy(reinterpret_cast<void*>(0x1527774),&delay,4);
    Word(0x18ca4b0)=U(after);
}
static void Start() {
    bvser32::Redirect();
    watch32::Install();
    calendar32::Prepare();
    static U methods[]={0,0,0,P(reinterpret_cast<void*>(VirtualPath))};
    static U* fs=methods;
    static U disk[24]{};
    disk[0x58/4]=P(&fs);
    Word(0x18ca488)=P(disk);
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    SetImport(0x10c55b8,reinterpret_cast<void*>(Event));
    SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
    HookJump(0x415cb0,reinterpret_cast<void*>(Allocate));
    HookJump(0xefcb40,reinterpret_cast<void*>(Thread));
    HookJump(0xefd710,reinterpret_cast<void*>(DestroyThread));
    HookJump(0xefd8b0,reinterpret_cast<void*>(NoThread));
    HookJump(0xb83ba0,reinterpret_cast<void*>(Name));
    HookJump(0x4167b0,reinterpret_cast<void*>(Wait));
    HookJump(0xefd3d0,reinterpret_cast<void*>(SleepUntil));
    SetImport(0x10c5574,reinterpret_cast<void*>(ThreadId));
    SetImport(0x10c55a8,reinterpret_cast<void*>(ThreadId));
    SetImport(0x10c551c,reinterpret_cast<void*>(Priority));
    Call(0x4d6170);
    Check(Call(0x4d6370)==manager && !watch32::Empty());
}
static void Init() { Call(0x4d8660); }
static void Stop() { Call(0x4d8690); }
static void End() { Call(0x109b040); Check(watch32::Empty()); }
} // namespace restest
