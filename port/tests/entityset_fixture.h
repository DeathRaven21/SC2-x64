#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>

namespace entityset {
using U=std::uint32_t;
constexpr unsigned units=8,types=5;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(unsigned n) { std::printf("%x,",n); }

constexpr const char* setup=R"(
for i=1,8 do _G['actor'..i]={id=i} end
local insert=table.insert
calls=0
table.insert=function(out,i,value)
    assert(i==calls+1)
    calls=calls+1
    insert(out,i,value)
end
)";
constexpr const char* collect=R"(
result=tostring(calls)..":"
for i=1,calls do result=result..out[i].id end
)";

template<class T> int Cases(unsigned count,const char* path) {
    T::Init();
    for (unsigned k=0;k<count;++k) {
        T s;
        s.Resize(k%11);
        s.Resize(k%4);
        s.Resize((k*7)%13);
        for (unsigned i=0;i<s.Count();++i) {
            unsigned n=(i*13+k)%19;
            s.SetCount(i,17);
            s.SetCount(i,2);
            s.SetCount(i,n);
            for (unsigned j=0;j<n;++j) {
                unsigned range=(i==3 || i>=4)?units+1:units+2;
                s.Set(i,j,(k+i*5+j*3)%range);
            }
        }
        s.Trace();
        FILE* f=std::fopen(path,"w+b");
        Check(f);
        s.Save(f);
        auto size=std::ftell(f);
        Check(size>0);
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        s.Resize(5);
        for (unsigned i=0;i<s.Count();++i) s.SetCount(i,23);
        s.Load(f);
        Check(std::ftell(f)==size);
        std::fclose(f);
        s.Trace();
        s.PruneAndConvert(k);
        std::puts("");
    }
    std::remove(path);
    T::Finish();
    return 0;
}
} // namespace entityset
