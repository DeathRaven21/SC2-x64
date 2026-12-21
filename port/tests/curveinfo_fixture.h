#pragma once
#include "float_fixture.h"
#include <vector>

namespace curveinfo {
struct Vector { float x,y,z; };
struct Batch {
    float bounds[4];
    std::vector<Vector> keys;
};
void Setup();
void Save(FILE*,const Batch&,unsigned);
void Read(FILE*,unsigned);
void Finish();

inline int Run(int argc,char** argv,const char* path) {
    int count=argc>1 ? std::atoi(argv[1]) : 256;
    Setup();
    floats::Random rnd{0x568050};
    auto* f=std::fopen(path,"w+b");
    if (!f) return 3;
    for (int i=0;i<count;++i) {
        unsigned n=i<16 ? i/4 : rnd.Next()%17;
        Batch b;
        for (auto& x:b.bounds) x=rnd.Value();
        for (unsigned j=0;j<n;++j) b.keys.push_back({rnd.Value(),rnd.Value(),rnd.Value()});
        std::rewind(f);
        Save(f,b,i%4);
        long size=std::ftell(f);
        if (size<=0 || size>4096) return 4;
        std::rewind(f);
        for (long j=0;j<size;++j) std::printf("%02x",std::fgetc(f));
        std::putchar(' ');
        std::rewind(f);
        Read(f,i%4);
        if (std::ftell(f)!=size) return 5;
        std::putchar('\n');
    }
    std::fclose(f);
    std::remove(path);
    Finish();
    return 0;
}
} // namespace curveinfo
