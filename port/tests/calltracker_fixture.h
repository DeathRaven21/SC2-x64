#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <map>

namespace tracker {
using U=uint32_t;
constexpr U Size=0x80000,File=44,Mutex=45;
static char memory[Size];
static U status,mode;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U MapFile(const char* name,U size) {
    Check(size==Size && !std::strcmp(name,"rts_call_tracker"));
    std::printf("F ");
    return mode==2 ? ~0u : File;
}
inline char* MapData(U file,U size) {
    Check(file==File && size==Size);
    std::printf("M ");
    return mode==3 ? nullptr : memory;
}
inline U OpenMutex(const wchar_t* name) {
    Check(!std::wcscmp(name,L"CallTrack"));
    std::printf("L ");
    return mode==4 ? 0 : Mutex;
}
inline U Wait(U lock) { Check(lock==Mutex); std::printf("W%u ",status); return status; }
inline void ReleaseLock(U lock) { Check(lock==Mutex); std::printf("R "); }
inline void CloseObject(U h) { if (h) std::printf("C%u ",h); }
inline void Error(int code) { std::printf("error %d ",code); }
inline U Read(const char* p) { U v; std::memcpy(&v,p,4); return v; }
inline void Output(float seconds) {
    Check(Read(memory)==Size);
    U bits;
    std::memcpy(&bits,&seconds,4);
    std::printf("%08x ",bits);
    auto* p=memory+4;
    if (*p==0 && p[1]==0) { std::puts("-");return; }
    std::map<U,U> ids{{0,0}};
    auto id=[&](U raw) { return ids.emplace(raw,U(ids.size())).first->second; };
    for (;*p;p+=21) {
        Check(p+21<memory+Size && !std::memcmp(p,"BOAE",5));
        U node=id(Read(p+5)),parent=id(Read(p+17));
        std::printf("%u/%u/%u/%u ",node,Read(p+9),Read(p+13),parent);
    }
    Check(!std::memcmp(p,"\0END",5));
    Check(memory[Size-1]==0);
    std::puts("end");
}
template<class VM> int Run(int n) {
    for (mode=1;mode<=4;++mode) {
        std::memset(memory,0x5a,sizeof memory);
        { VM vm; Check(!vm.Start()); }
        std::puts("");
    }
    mode=0;
    std::memset(memory,0x5a,sizeof memory);
    VM vm;
    Check(vm.Start());
    Output(vm.Remaining());
    vm.Begin();
    static const float steps[]={0.f,0.5f,0.125f,0.25f,-0.5f,0.25f,0.5f,0.75f,2.f,0.5f};
    for (int i=0;i<n;++i) {
        status=i%7==0 ? 258u : i%13==0 ? 128u : 0;
        vm.Record(i);
        vm.Tick(steps[i%10]);
        Output(vm.Remaining());
    }
    vm.End();
    return 0;
}
} // namespace tracker
