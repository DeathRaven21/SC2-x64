#include "orig32.h"
#include "../allocprofile_fixture.h"
#include <windows.h>

static U* threads[3];
static U lockDepth;
static U& At(U p) { return *reinterpret_cast<U*>(p); }
static U& Active() { return At(P(OrigTlsBlock())+8); }
static void WINAPI Enter(void* cs) {
    Check(P(cs)==0x18ca350 && !Active());
    ++lockDepth;
}
static void WINAPI Leave(void* cs) {
    Check(P(cs)==0x18ca350 && !Active() && lockDepth);
    --lockDepth;
}
static void WINAPI Break() { ++breaks; }
static void* __cdecl Resize(void* p,size_t n) { return std::realloc(p,n); }
static void Start() {
    SetImport(0x10c5488,reinterpret_cast<void*>(&Enter));
    SetImport(0x10c5484,reinterpret_cast<void*>(&Leave));
    SetImport(0x10c535c,reinterpret_cast<void*>(&Break));
    HookJump(0xbbb800,reinterpret_cast<void*>(&Resize));
    Check(Call(0xbb9d90)==0x18f3280);
    U temp[3]{};
    Check(Call(0xbb9940,{0,0,0,0,P(temp)})==P(temp));
    Call(0xbb8e50,{P(temp)});
    Check(!temp[1] && !temp[2]);
    const char* names[]{"render","sim",""};
    for (U i=0; i<3; ++i) {
        auto* p=threads[i]=static_cast<U*>(std::calloc(1,0x18e720));
        Check(Call(0xbb8d70,{},{P(p),P(names+i)})==P(p));
        At(0x18ca368+4*i)=P(p);
    }
    At(0x18ca7a8)=3;
    Active()=P(threads[0]);
    Check(Call(0xbb8cf0,{0x76543210})==0x76543210);
    Check(Call(0xbb8d10,{0x12345678})==0x12345678);
    for (U reason=0; reason!=4; ++reason) Call(0xbb8d60,{},{0,reason,0});
    Check(Active()==P(threads[0]));
    Active()=0;
}
static void Bind(int i) { Active()=P(threads[i]); }
static void Suspend() { Call(0xbb92d0); }
static void Resume() { Call(0xbb92f0); }
static void Rename(const char* name) { Call(0xbb9050,{0,0,P(&name)}); }
static void Detail(bool value) { At(Active()+0x18e718)=value; }
static void Begin(U site,U key) { Call(0xbb93a0,{0,Active()},{site,key}); }
static void End(U key) { Call(0xbb93e0,{0,0,key,0,Active()}); }
static void Alloc(U a,U n) { Call(0xbb9090,{0,0,n},{a}); }
static void Free(U a,U n) { Call(0xbb9120,{},{a,n}); }
static void Finish() {
    Active()=0;
    At(0x18ca7a8)=0;
    for (auto* p : threads) {
        Call(0xbb8e90,{},{P(p)});
        std::free(p);
    }
    Call(0xbb8d20);
    Check(!At(0x18f3284) && !At(0x18f3288));
    Check(Call(0xbb9d90)==0x18f3280);
    Call(0xbb9dd0);
    Check(!At(0x18f3284) && !At(0x18f3288) && !lockDepth);
}
static bool HasEarlyFree(U a) {
    U result=0;
    Check(Call(0xbba1b0,{0,0,0,0,P(&a),P(&result)})==P(&result));
    return result!=At(0x18f3284);
}
static void DumpState() {
    int t=-1;
    U current=Call(0xbb9080);
    for (int i=0; i<3; ++i) {
        U p=P(threads[i]);
        if (p==current) t=i;
        U root=At(p+0x7d04), depth=At(p+0x7d00), pending=At(p+0x18e714);
        State(depth,pending,At(p+0x7d10),At(root+8),reinterpret_cast<const char*>(At(root+4)));
        for (U j=0; j<depth; ++j) {
            U* f=threads[i]+8*j;
            Frame(f[0],f[1],f[3],f[4],bool(f[2]));
        }
        for (U j=0; j<pending; ++j) Event(At(p+0x7d14+8*j),At(p+0x7d18+8*j));
    }
    Mark(t,At(0x18f3288),HasEarlyFree(9),HasEarlyFree(19));
}
struct Stream {
    U* vf;
    char *rstart,*rpos,*rend,*start,*pos,*end;
};
static bool __thiscall Write(Stream* s,const char* bytes,unsigned n) {
    Check(!Active() && lockDepth);
    return Overflow(s->pos,s->end,bytes,n);
}
static void Snapshot(U bytes) {
    Reset(bytes);
    U vt[8]{};
    vt[7]=P(reinterpret_cast<void*>(&Write));
    Stream stream{vt,nullptr,nullptr,nullptr,data,data,data+capacity};
    auto* ptr=&stream;
    U current=Active();
    Call(0xbb9300,{0,0,0,0,0,P(&ptr)});
    Check(current==Active() && !lockDepth);
    PrintSnapshot(stream.pos);
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1 ? std::atoi(argv[1]) : 1000);
}
