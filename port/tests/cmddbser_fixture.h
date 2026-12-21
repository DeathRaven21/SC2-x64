#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace dbser {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { std::printf("%x,",n); }
constexpr U capacity=17;

// The one-word command body isolates the database's pointer ownership and
// ID assignment from the command field serializer, which has its own test.
template<class T> int Cases(U count,const char* path) {
    T::Init();
    for (U k=0;k<count;++k) {
        T sample;
        U n=k%capacity;
        FILE* file=std::fopen(path,"w+b");
        Check(file);
        U mode=k%6;
        bool withSim=(k%5)!=0;
        sample.Save(file,mode,withSim,n);
        auto bytes=std::ftell(file);
        Check(bytes>0);
        std::rewind(file);
        for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
        std::rewind(file);
        sample.Load(file,mode,withSim,n);
        Check(std::ftell(file)==bytes);
        std::fclose(file);
        std::puts("");
    }
    std::remove(path);
    T::Finish();
    return 0;
}
} // namespace dbser
