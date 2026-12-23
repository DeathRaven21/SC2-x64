#pragma once
#include <algorithm>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>
#include <vector>

namespace apptrace {
using U=std::uint32_t;
using Counter=std::int64_t;
inline U trial;
inline std::vector<unsigned char> output;
inline bool nested;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"app trace %u line %d\n",trial,line);std::abort(); }
}
inline bool Open(const char* name,const char* mode) {
    Check(!std::strcmp(name,"test-memory") && !std::strcmp(mode,"wb"));
    return (trial/32)%5!=1;
}
inline Counter Frequency() { return 10000000032ll+trial; }
inline Counter Now() { return 4738000700000ll+trial*536; }
inline U Thread() { return trial%4+123; }
inline U Site(U i) {
    U id=1+((i*23+trial*2)%347);
    return (id*617u)^((i&8)?0x80000000u:0);
}
inline unsigned Capture(unsigned limit,U* frames) {
    Check(limit==64);
    U length=(trial%13)==11?64:trial%9;
    for (U i=0;i<length;++i) frames[i]=Site(i%51);
    return length;
}
inline std::string Name(U id) {
    return (id&4)?std::string(120,'X'):"test"+std::to_string(id);
}
inline std::string Source(U id) { return "local/"+std::to_string(id%57)+".cpp"; }
inline U Displacement(U id) { return id*79; }
inline U Line(U id) { return id%105; }
inline U Offset(U id) { return id%17; }
inline void Append(const void* data,std::size_t length) {
    auto* bytes=static_cast<const unsigned char*>(data);
    output.insert(output.end(),bytes,bytes+length);
}
inline void Print() {
    static const char hex[]="0123456789abcdef";
    std::string compact;
    compact.reserve(output.size()*2);
    for (auto byte:output) {
        compact.push_back(hex[byte>>4]);
        compact.push_back(hex[byte&15]);
    }
    std::printf(" %s",compact.c_str());
}
inline void Entry(U id,bool inserted,U count,U buckets,double load) {
    std::printf(" %x.%u.%u.%u.%.9f",id,unsigned(inserted),count,buckets,load);
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    T target;
    for (U i=0;i<384;++i) target.Insert(Site(i%315));
    std::putchar('\n');
    for (trial=0;trial<count;++trial) {
        std::printf("%u",trial);
        output.clear();
        if (!(trial%32)) target.Reset();
        nested=bool(trial&2);
        target.Event(trial&1,trial*82713u,1234u+trial%5);
        nested=false;
        Print();
        target.Inspect(Site(3),trial%8==7);
        std::putchar('\n');
    }
    return 0;
}
} // namespace apptrace
