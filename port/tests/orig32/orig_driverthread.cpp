#include "orig32.h"
#include "../driverthread_fixture.h"

namespace driverthread {
inline U& W(U address) { return *reinterpret_cast<U*>(address); }
struct Original : Script {
    U driver[0x1f0/4]{},profile[4]{};
    int events=0,threads=0;
    static inline Original* self=nullptr;

    static U __stdcall Process() { return 10; }
    static U __stdcall Thread() { return 11; }
    static int __stdcall VersionInfo(U* data) {
        Check(data[0]==0x114);
        const wchar_t* service;
        bool ok=self->Version(data[4],data[1],data[2],service);
        std::wcscpy(reinterpret_cast<wchar_t*>(data+5),service);
        return ok;
    }
    static int __stdcall ProcessMask(U handle,U* process,U* system) {
        Check(handle==10);
        *process=self->Allowed();
        *system=~0u;
        return 1;
    }
    static void __stdcall SystemInfo(U* info) { info[5]=self->Count(); }
    static int __stdcall GetNode(U processor,unsigned char* node) {
        *node=static_cast<unsigned char>(self->Node(processor));
        return 1;
    }
    static int __stdcall NodeMask(U node,std::uint64_t* mask) {
        return self->Mask(node&255,*mask);
    }
    static U __stdcall Affinity(U thread,U mask) {
        Check(thread==11);
        self->Pin(mask);
        return 1;
    }
    static void __cdecl SetPrecision(U value,U mask) { self->Precision(value,mask); }
    static void __thiscall SetName(const char* text) { self->Name(text); }
    static bool __cdecl Option(const char* name,U count) {
        Check(!count);
        if (!std::strcmp(name,"/NUMA")) return self->Numa();
        Check(!std::strcmp(name,"/NUMAbad"));
        return self->Other();
    }
    static const wchar_t* __cdecl Find(const wchar_t* text,const wchar_t* key) {
        return std::wcsstr(text,key);
    }
    static U __cdecl Profile() { return P(self->profile); }
    static U __cdecl NoSession() { return 0; }
    static U __stdcall Heap() { return 88; }
    static void* __stdcall Allocate(U heap,U flags,U bytes) {
        Check(heap==88 && !flags && bytes==40);
        ++self->threads;
        return std::calloc(1,bytes);
    }
    static int __stdcall Free(U heap,U flags,void* data) {
        Check(heap==88 && !flags);
        std::free(data);
        --self->threads;
        return 1;
    }
    static U __stdcall Event(U attr,U manual,U active,U name) {
        Check(!attr && manual==1 && !active && !name);
        ++self->events;
        return 99;
    }
    static int __stdcall Close(U event) {
        Check(event==99);
        --self->events;
        return 1;
    }
    // Capture the original boost::thread callback, then invoke it directly
    // with a failed session launch. No operating-system worker is created.
    static void __thiscall Start(U worker,U argument) {
        Check(!argument && !W(worker) && !W(worker+4));
        U data=W(worker+8);
        Check(W(data)==0x1380964 && W(data+4)==1);
        Check(W(data+0x20)==0x86bc30 && W(data+0x24)==P(self->driver));
    }
    static void Setup() {
        W(0x18ca4d0)=1;
        HookJump(0x41f790,reinterpret_cast<void*>(Option));
        HookJump(0xf04758,reinterpret_cast<void*>(Find));
        HookJump(0xf03fc8,reinterpret_cast<void*>(SetPrecision));
        HookJump(0xb83ba0,reinterpret_cast<void*>(SetName));
        HookJump(0x518ce0,reinterpret_cast<void*>(Profile));
        HookJump(0x873980,reinterpret_cast<void*>(NoSession));
        HookJump(0xefcb40,reinterpret_cast<void*>(Start));
        SetImport(0x10c54e8,reinterpret_cast<void*>(VersionInfo));
        SetImport(0x10c559c,reinterpret_cast<void*>(Process));
        SetImport(0x10c557c,reinterpret_cast<void*>(ProcessMask));
        SetImport(0x10c54bc,reinterpret_cast<void*>(SystemInfo));
        SetImport(0x10c54b8,reinterpret_cast<void*>(GetNode));
        SetImport(0x10c54b4,reinterpret_cast<void*>(NodeMask));
        SetImport(0x10c5574,reinterpret_cast<void*>(Thread));
        SetImport(0x10c5578,reinterpret_cast<void*>(Affinity));
        SetImport(0x10c5594,reinterpret_cast<void*>(Heap));
        SetImport(0x10c558c,reinterpret_cast<void*>(Allocate));
        SetImport(0x10c5590,reinterpret_cast<void*>(Free));
        SetImport(0x10c55b8,reinterpret_cast<void*>(Event));
        SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
    }
    void Run() {
        self=this;
        U worker[3]{};
        Check(Call(0x86fd70,{},{P(worker),0x86bc30,P(driver)})==P(worker));
        U data=worker[2];
        Check(threads==1 && events==1);
        Call(W(W(data)+4),{0,data});
        Check(driver[0x98/4]==5 && !driver[0x30/4]);
        Call(0x415de0,{},{data});
        Check(!threads && !events);
        Color(profile[3]);
        self=nullptr;
    }
};
} // namespace driverthread
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    driverthread::Original::Setup();
    return driverthread::Cases<driverthread::Original>(argc,argv);
}
