#include "orig32.h"
#include "../calltracker_fixture.h"

namespace tracker {
static U& At(U a) { return *reinterpret_cast<U*>(a); }
static U& Active() { return At(P(OrigTlsBlock())+8); }
static U __stdcall Create(U file,U sa,U prot,U hi,U bytes,const char* name) {
    Check(file==~0u && !sa && prot==4 && !hi);
    return MapFile(name,bytes);
}
static void* __stdcall View(U file,U access,U high,U low,U bytes) {
    Check(access==0xf001f && !high && !low);
    return MapData(file,bytes);
}
static U __stdcall Lock(U sa,U owned,const wchar_t* name) {
    Check(!sa && !owned);
    return OpenMutex(name);
}
static U __stdcall Last() { return mode==1 ? 183 : mode==4 ? 5 : 0; }
static U __stdcall Try(U h,U time) { Check(!time);return Wait(h); }
static U __stdcall Unlock(U h) { ReleaseLock(h);return 1; }
static U __stdcall Close(U h) { CloseObject(h);return 1; }
static U __stdcall Unmap(void* p) { Check(p==memory+4);std::printf("U ");return 1; }
static void __stdcall Critical(U cs) { Check(cs==0x18ca350); }
static void __cdecl Log(const char* name,int code) {
    Check(!std::strcmp(name,"CreateMutex error: %d\n"));
    Error(code);
}
static void* __cdecl Resize(void* p,U n) { return std::realloc(p,n); }
static void Prepare() {
    SetImport(0x10c54d0,reinterpret_cast<void*>(Create));
    SetImport(0x10c5544,reinterpret_cast<void*>(View));
    SetImport(0x10c54d4,reinterpret_cast<void*>(Lock));
    SetImport(0x10c552c,reinterpret_cast<void*>(Last));
    SetImport(0x10c55ac,reinterpret_cast<void*>(Try));
    SetImport(0x10c5564,reinterpret_cast<void*>(Unlock));
    SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
    SetImport(0x10c5540,reinterpret_cast<void*>(Unmap));
    SetImport(0x10c5488,reinterpret_cast<void*>(Critical));
    SetImport(0x10c5484,reinterpret_cast<void*>(Critical));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    HookJump(0xbbb800,reinterpret_cast<void*>(Resize));
}
struct Original {
    U raw[7]{},thread=0;
    bool Start() {
        Call(0x5388f0,{P(raw)});
        Check(raw[0]==0x3f800000 && !raw[1] && raw[2]==~0u);
        Call(0x538950,{P(raw)});
        Check(raw[4]==Size && raw[5]);
        return raw[3] && raw[6];
    }
    void Begin() {
        Call(0xbb9d90);
        const char* name="worker";
        thread=P(std::calloc(1,0x18e720));
        Call(0xbb8d70,{},{thread,P(&name)});
        At(0x18ca368)=thread;
        At(0x18ca7a8)=1;
        Active()=thread;
    }
    void Record(int i) {
        Call(0xbb93a0,{0,thread},{U(100+i%3),1});
        Call(0xbb9090,{0,0,U(7+i%32)},{U(4096+i*128)});
        Call(0xbb93e0,{0,0,1,0,thread});
    }
    void Tick(float dt) {
        U bits;
        std::memcpy(&bits,&dt,4);
        Call(0x538b10,{0,0,0,0,P(raw)},{bits});
    }
    float Remaining() {
        float v;
        std::memcpy(&v,raw+1,4);
        return v;
    }
    void End() {
        Active()=0;
        At(0x18ca7a8)=0;
        Call(0xbb8e90,{},{thread});
        std::free(reinterpret_cast<void*>(thread));
        Call(0xbb9dd0);
    }
    ~Original() {
        Call(mode ? 0x538920 : 0x538ac0,{0,0,0,0,P(raw)});
        // If MapViewOfFile failed, x86 left the handle open. Account for
        // explicit teardown here while x64 owns and closes the file.
        if (mode==3) CloseObject(File);
        Call(0x509fb0,{},{raw[5]});
        std::free(reinterpret_cast<void*>(raw[5]));
    }
};
} // namespace tracker
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    tracker::Prepare();
    return tracker::Run<tracker::Original>(argc>1 ? std::atoi(argv[1]) : 512);
}
