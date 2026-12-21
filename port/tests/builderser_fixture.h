#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace builderser {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U value) { std::printf("%x,",value); }
constexpr U count=5;
struct Sample {
    U k;
    U Seed() const { return 0x9e3779b9u*k; }
    bool Bit(U bit) const { return (Seed()>>bit)&1; }
    U Mode() const { return k%4; }
    U Repairs() const { return Seed()%(count+1); }
    U Arms() const { return (Seed()>>4)%(count+1); }
    bool Command() const { return Bit(0) && Bit(8); }
    bool Driver() const { return Bit(7); }
    bool Site() const { return Bit(9); }
    float Coord(U i) const { return (int((Seed()>>(10*i))&1023)-511)*.25f; }
};

template<class T> int Run(int argc,char** argv,const char* path) {
    T::Init();
    const U n=argc>1?std::atoi(argv[1]):256;
    for (U i=0;i<n;++i) {
        T context;
        Sample s{i};
        FILE* file=std::fopen(path,"w+b");
        Check(file);
        context.Save(file,s);
        auto bytes=std::ftell(file);
        Check(bytes>0);
        std::rewind(file);
        for (int c;(c=std::fgetc(file))!=EOF;) std::printf("%02x",c);
        std::rewind(file);
        context.Load(file,s);
        Check(std::ftell(file)==bytes);
        std::fclose(file);
        std::puts("");
    }
    std::remove(path);
    T::Finish();
    return 0;
}
} // namespace builderser
