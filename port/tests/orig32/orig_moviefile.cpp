#include "orig32.h"
#include "vector_unwind.h"
#include "../moviefile_fixture.h"

namespace moviefile {
static U objects[2][12],events,allocations,lockDepth,closed,worker;
static bool wake;
static void* __cdecl Allocate(U n,U heap,const char* name,U align) {
    Check(n==48 && heap==78 && align==4 && allocations<2);
    Check(!std::strcmp(name,"CriSmpMvFileReaderWin32fsMulti"));
    return objects[allocations++];
}
static void __cdecl Release(U* p,U bytes) {
    Check(bytes==48 && p[0]==0x1335ffc && p[1]==0);
    --allocations;
}
static U __stdcall Event(U a,U b,U c,U d) {
    Check(!a && !b && !c && !d && events<4);
    return 100+events++;
}
static U __stdcall Thread(U a,U b,U fn,U user,U opts,U out) {
    Check(!a && !b && !user && !opts && !out && events==4 && fn==0xa6f360);
    worker=fn;
    return 205;
}
static U __stdcall Priority(U h,U priority) { Check(h==205 && priority==1); return 1; }
static void __stdcall Critical(U p) { Check(p==0x18c98b8 && !lockDepth); }
static void __stdcall Enter(U p) { Critical(p); ++lockDepth; }
static void __stdcall Leave(U p) { --lockDepth; Critical(p); }
static U __stdcall Signal(U event) { Check(!lockDepth && (event==100 || event==101)); wake=event==100; return 1; }
static U __stdcall Wait(U h,U delay) { Check(!wake && h==205 && delay==~0u); return 0; }
static U __stdcall Next(U count,U set,U all,U delay) {
    Check(!lockDepth && count==2 && set==0x18ca600 && !all && delay==~0u);
    if (!wake) return 1;
    wake=false;
    return 0;
}
static U __stdcall CloseHandle(U h) {
    Check(!lockDepth);
    if (h==205 || h==100 || h==101) { ++closed; return 1; }
    return moviefile::Close(h);
}
static U __stdcall Convert(U page,U flags,const char* path,U count,wchar_t* out,U limit) {
    Check(!lockDepth && page==65001 && !flags && count==260 && limit==260);
    for (U i=0;i<260;++i) out[i]=path[i];
    return count;
}
static U __stdcall OpenFile(const wchar_t* path,U access,U share,U attr,U create,U flags,U tmpl) {
    Check(!lockDepth && access==0x80000000 && share==3 && !attr && create==3 && flags==0x8000000 && !tmpl);
    char out[260];
    for (U i=0;i<260;++i) out[i]=char(path[i]);
    return moviefile::Open(out);
}
static U __stdcall ReadFile(U h,void* out,U bytes,U* got,U overlapped) {
    Check(!overlapped && !lockDepth);
    return moviefile::Read(h,out,bytes,*got);
}
static U __stdcall SeekFile(U h,int delta,U high,U origin) {
    Check(!high && !lockDepth);
    return moviefile::Seek(h,delta,origin);
}
static U __stdcall SizeFile(U h,Wide* out) { *out=moviefile::Size(h); return 1; }

struct Original {
    U readers[2];
    U Q() { return vector32::Read(0x18ca60c); }
    U Pending() { return vector32::Read(Q()+0x1c); }
    U Capacity() { return vector32::Read(Q()+0x14); }
    Original() {
        events=closed=0;
        Check(!vector32::Read(0x18ca5fc) && !allocations);
        std::memset(objects,0,sizeof objects);
        for (auto& p:readers) {
            p=Call(0xa6f4f0,{0,0,0,0,0,78});
            Check(vector32::Read(p)==0x139c688 && events==4 && vector32::Read(p+16)==~0u && vector32::Read(p+20)==~0u);
        }
        Check(vector32::Read(0x18ca5fc)==2);
    }
    ~Original() {
        for (auto p:readers) Call(0xa6f5a0,{0,p});
        Check(closed==3 && !vector32::Read(0x18ca5fc) && !allocations);
    }
    void State(U i) {
        U p=readers[i];
        Trace('o',Call(0xa6f700,{0,p})); Trace('c',Call(0xa6f720,{0,p})); Trace('r',Call(0xa6f710,{0,p}));
        Trace('n',Call64(0xa6f730,{0,p})); Trace('t',vector32::Read(p+24));
    }
    void Open(U i,const char* name) { Call(0xa6f5d0,{0,readers[i]},{P(name)}); }
    void Close(U i) { Call(0xa6f630,{0,readers[i]}); }
    void Read(U i,void* dst,Wide n) { Call(0xa6f690,{0,readers[i]},{P(dst),U(n),U(n>>32)}); }
    void Drain() { Call(worker,{},{0}); Check(!Pending() && !wake && !lockDepth); }
    Wide Seek(U i,std::int64_t offset,U mode) {
        return Call64(0xa6f740,{0,readers[i]},{U(offset),U(Wide(offset)>>32),mode});
    }
    Wide Size(U i) { return Call64(0xa6f7b0,{0,readers[i]}); }
};

static void Prepare() {
    HookJump(0xf40736,reinterpret_cast<void*>(Allocate));
    HookJump(0xf4067c,reinterpret_cast<void*>(Release));
    SetImport(0x10c5570,reinterpret_cast<void*>(Event));
    SetImport(0x10c5498,reinterpret_cast<void*>(Thread));
    SetImport(0x10c551c,reinterpret_cast<void*>(Priority));
    SetImport(0x10c5494,reinterpret_cast<void*>(Critical));
    SetImport(0x10c5490,reinterpret_cast<void*>(Critical));
    SetImport(0x10c5488,reinterpret_cast<void*>(Enter));
    SetImport(0x10c5484,reinterpret_cast<void*>(Leave));
    SetImport(0x10c55b4,reinterpret_cast<void*>(Signal));
    SetImport(0x10c55ac,reinterpret_cast<void*>(Wait));
    SetImport(0x10c548c,reinterpret_cast<void*>(Next));
    SetImport(0x10c55bc,reinterpret_cast<void*>(CloseHandle));
    SetImport(0x10c5474,reinterpret_cast<void*>(Convert));
    SetImport(0x10c5558,reinterpret_cast<void*>(OpenFile));
    SetImport(0x10c5550,reinterpret_cast<void*>(ReadFile));
    SetImport(0x10c5480,reinterpret_cast<void*>(SeekFile));
    SetImport(0x10c547c,reinterpret_cast<void*>(SizeFile));
    Check(!std::strcmp(reinterpret_cast<const char*>(vector32::Read(0xa6fdf0+27)),"deque<T> too long"));
    for (U entry:{0xa6ebd0u,0xa6f1a0u}) {
        U base=0x139c688;
        Check(Call(entry,{0,P(&base)},{0})==P(&base) && base==0x1335ffc);
    }
}
} // namespace moviefile

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    moviefile::Prepare();
    return moviefile::Run<moviefile::Original>(argc,argv);
}
