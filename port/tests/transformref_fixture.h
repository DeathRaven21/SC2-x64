#pragma once
#include "float_fixture.h"
namespace transforms {
struct Values { float data[7]; };
void Setup();
void Save(FILE*,const Values&,unsigned,unsigned);
void Load(FILE*,Values&,unsigned,unsigned);
void Finish();

inline int Run(int argc,char** argv,const char* path) {
    int count=argc>1 ? std::atoi(argv[1]) : 1024;
    Setup();
    auto* f=std::fopen(path,"w+b");
    if (!f) return 2;
    floats::Random r{0x521ea0};
    for (int i=0;i<count;++i) {
        Values source{},target{};
        for (float& v:source.data) v=floats::FromBits(r.Next());
        if (i%5==0) source.data[0]=floats::FromBits(0x7f800c01);
        if (i%7==0) source.data[3]=-0.f;
        if (i%11==0) source.data[6]=floats::FromBits(0xff800123);
        unsigned type=unsigned(i%3),mode=unsigned(i/3)%4;
        std::rewind(f);
        Save(f,source,type,mode);
        long size=std::ftell(f);
        if (size<=0 || size>200) return 3;
        std::rewind(f);
        for (long j=0;j<size;++j) std::printf("%02x",std::fgetc(f));
        std::putchar(' ');
        std::rewind(f);
        Load(f,target,type,mode);
        if (size!=std::ftell(f)) return 4;
        floats::Print(target);
        std::puts("");
    }
    std::fclose(f);
    std::remove(path);
    Finish();
    return 0;
}
} // namespace transforms
