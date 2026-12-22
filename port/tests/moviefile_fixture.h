#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace moviefile {
using U=std::uint32_t;
using Wide=std::uint64_t;
inline U trial,reads,cursor[2];
inline char paths[2][260]={"reader-0","reader-1"};
inline unsigned char data[128][64]{};
inline void (*spill)();
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"moviefile %u, line %d\n",trial,line); std::abort(); }
}
inline void Trace(char op,Wide n) { std::printf("%c%llu ",op,(unsigned long long)n); }
inline U Open(const char* path) {
    U i=path[7]-'0';
    Check(i<2 && !std::strcmp(path,paths[i]));
    Trace('O',i);
    cursor[i]=(trial*2538357u+6553*i);
    return (trial+i)%17==1 ? ~0u : i+1;
}
inline bool Close(U handle) {
    Trace('C',handle);
    return handle!=~0u && (trial+handle)%13!=7;
}
inline bool Read(U handle,void* dst,U bytes,U& got) {
    Check(bytes<=64);
    unsigned n=reads++;
    Trace('R',handle);
    Trace('B',bytes);
    if (n==9 && spill) spill();
    got=0;
    if (handle==~0u || (trial+n)%11==3) return false;
    auto& at=cursor[handle-1];
    got=bytes ? (trial+n*7)%(bytes+1) : 0;
    std::memset(dst,int(at&255),got);
    at+=got;
    return true;
}
inline U Seek(U handle,int delta,U mode) {
    Check(mode<=2);
    Trace('S',mode);
    Trace('D',U(delta));
    if (handle==~0u || (trial%13==7 && (delta || mode!=1))) return ~0u;
    auto& p=cursor[handle-1];
    p=(mode==0?0:mode==1?p:90000u)+U(delta);
    return p;
}
inline Wide Size(U handle) { return handle==~0u ? 0 : ((Wide(trial+1)<<32)+handle*0x196fe3); }
template<class Group> void Script(Group& group) {
    reads=0;
    std::memset(data,0xc5,sizeof data);
    auto snapshot=[&] {
        Trace('Q',group.Pending()); Trace('A',group.Capacity());
        for (U i=0;i<2;++i) group.State(i);
    };
    snapshot();
    for (U i=0;i<2;++i) group.Open(i,paths[i]);
    snapshot();
    group.Drain();
    snapshot();
    for (U i=0;i<2;++i) {
        Trace('Z',group.Size(i));
        auto offset=std::int64_t(Wide(trial+1)<<32)+int(trial%907)-755;
        Trace('P',group.Seek(i,offset,(trial+i)%5));
    }
    static Group* current;
    current=&group;
    spill=[]{
        for (U n=35;n<74;++n) current->Read((n+trial)&1,data[n],(Wide(1)<<32)+((n+trial)%59));
        Trace('q',current->Pending());
        Trace('a',current->Capacity());
    };
    for (U i=0;i<1+trial%33;++i)
        group.Read((i+trial)&1,data[i],(Wide(trial%3)<<32)+((i+trial)%65));
    snapshot();
    group.Drain();
    spill=nullptr;
    snapshot();
    for (U i=0;i<2;++i) group.Close(i);
    snapshot();
    group.Drain();
    snapshot();
    if (trial%3==2) {
        group.Open(0,paths[0]);
        snapshot();
        group.Read(0,data[84],20);
        group.Close(0);
        group.Drain();
        snapshot();
    }
    U digest=0;
    for (const auto& row:data) for (auto b:row) digest=digest*37+b;
    Trace('H',digest);
    std::puts("");
}

template<class Group> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<count;++trial) {
        Group group;
        Script(group);
    }
    return 0;
}
} // namespace moviefile
