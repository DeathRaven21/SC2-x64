#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>

namespace researchbuff {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::string Key(U k) {
    auto prefix=k%4==0?"B":k%4==1?"BUFF_SURFACE_DAMAGE_":k%4==2?"UNIT_":"unit_";
    return prefix+std::to_string(k);
}
inline std::string Source(U k,U value) {
    return "latest={Damage={Add="+std::to_string(value)+"}};"
           "assert(UIRegisterResearchBuff('"+Key(k)+"',latest)==latest)";
}
inline std::string Template(const std::string& key) { return "<"+key+",Damage>"; }
inline void StringPair(const std::string& a,const std::string& b) {
    std::printf("%s=%s ",a.c_str(),b.c_str());
}
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        T t(i);
        std::printf("%u ",i);
        U count=i%25,k=i*0x41c64e6du+12345;
        for (U j=0;j<count;++j) {
            k=k*1664525u+1013904223u;
            U id=i%3==0?j:i%3==1?count-1-j:k%21;
            t.Insert(id,j);
            if (!(j%4)) t.Insert(id,j+40);
        }
        t.Pair(Key(i%7),Key((i+1)%13));
        t.Dump();
        for (auto& query:{Key(i%25),Key(0),Key(1),Key(8),std::string("UNIT"),std::string("z")})
            t.Lookup(query);
        auto size=t.Size(),first=k%(size+1),last=first+(k>>8)%(size-first+1);
        t.Erase(first,last);
        t.Dump();
        if (t.Size()) {
            U index=i%t.Size();
            t.Erase(index,index+1);
            t.Dump();
        }
        if (i&2) { t.Clear();t.Dump(); }
        std::puts("");
    }
    return 0;
}
} // namespace researchbuff
