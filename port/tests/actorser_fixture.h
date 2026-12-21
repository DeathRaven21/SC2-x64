#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace actorser {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Emit(U value) { std::printf("%x,",value); }
struct Sample {
    U k;
    U shape=(k/5)%5;
    U mode=k%5;
    bool Current() const { return shape<3; }
    bool Previous() const { return shape>0 && shape<4; }
    bool Same() const { return shape==2; }
    float Scale(U i) const { return float(int((k*17+i)%87)-39)*.265625f; }
    float Time(U i) const { return float(k*43+i)*.03125f; }
};
template<class T> int Cases(int argc,char** argv,const char* path) {
    T test;
    U n=argc>1?std::atoi(argv[1]):256;
    for (U i=0;i<n;++i) {
        FILE* f=std::fopen(path,"w+b");
        Check(f);
        test.Save(f,Sample{i});
        auto size=std::ftell(f);
        Check(size>0);
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        test.Load(f,Sample{i});
        Check(std::ftell(f)==size);
        std::fclose(f);
        std::puts("");
    }
    std::remove(path);
    return 0;
}
} // namespace actorser
