#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cwchar>
#include <cstring>
#include <string>
#include <vector>

namespace appentry {
using Word=std::uint32_t;
inline Word trial;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"app entry case %u line %d\n",trial,line); std::abort(); }
}
inline void Text(const char* s) { std::printf(" [%s]",s); }
inline std::int64_t Ticks() { Text("begin");return 9876543210ll+trial; }
inline double Seconds() {
    static const double v[]={0.,.49999999,.5,.501,1.5,2.5,59.5,60.,61.1,3599.99,3600.,3661.5,
                             87345.25,10000000.9,-.5,-3.7,-3605.0,2147483648.0};
    return v[trial%(sizeof(v)/sizeof(*v))];
}
inline void Message(const wchar_t* body,const wchar_t* title) {
    Check(!std::wcscmp(title,L"Waiting") && !std::wcscmp(body,L"Attach the debugger and click OK."));
    Text("message");
}
inline void Trace(const char* path) { std::printf(" trace[%s]",path); }
inline Word Available() {
    auto mask=(Word(1)<<(trial/16%32))|(Word(1)<<(trial*7%32));
    std::printf(" mask%x",mask);
    return mask;
}
inline void Pin(std::uintptr_t m) { std::printf(" pin%llx",static_cast<unsigned long long>(m)); }
inline void Cache() { Text("cache"); }
inline void Read(Word id,Word size,Word* out) {
    Check(id==0x3a || id==0x34 || id==0x32);
    Check(size==(id==0x32?24u:8u));
    std::printf(" read%x",id);
    out[0]=size;
    for (Word j=1;j<size/4;++j) out[j]=(trial>>(id%5))^((j+7)*37);
}
inline void Apply(Word id,Word size,const Word* data) {
    Check(size==data[0]);
    std::printf(" write%x",id);
    for (Word i=0;i<size/4;++i) std::printf(".%x",data[i]);
}
inline int Metric(int id) { Check(id==0x57);Text("metric");return 0; }
inline int Result() { return int(0x87963319u*trial); }
inline void Loop(bool names) { std::printf(" run%d",int(names)); }
inline Word FaultCode() { return 0x2300+trial; }
inline void Dump(unsigned code,const void* where,unsigned build) {
    Check(where==&trial && code==FaultCode());
    std::printf(" fault%x.%u",code,build);
}
template<class T> int Exercise(int argc,char** argv) {
    Word count=argc>1?Word(std::atoi(argv[1])):2048;
    T target;
    for (trial=0;trial<count;++trial) {
        std::vector<const char*> args{"dummy.exe"};
        if (trial&1) args.push_back("/waitForDebugger");
        if (trial&2) args.push_back("/AQTime");
        if (trial&4) { args.push_back("/alloclog");args.push_back((trial&64)?"short":"memory log with spaces"); }
        if (trial&8) args.push_back("/singleproc");
        if (trial&16) args.push_back("/purgecache");
        if (trial&32) args.push_back("/mediacenter");
        if (trial&128) args.push_back("/AllocLog");
        std::printf("%u",trial);
        int result=target.Start(int(args.size()),args.data());
        Check(result==Result());
        std::printf(" exit%d",result);
        if (!(trial%17)) target.Report();
        std::putchar('\n');
    }
    return 0;
}
} // namespace appentry
