#pragma once
#include "float_fixture.h"
namespace mathref {
struct Record { uint32_t data[16]; };
void Setup();
void Finish();
void Save(FILE*,const Record&,unsigned type,bool direct);
void Load(FILE*,Record&,unsigned type,bool direct);
inline int Run(int argc,char** argv,const char* path) {
    int count=argc>1 ? std::atoi(argv[1]) : 2048;
    Setup();
    auto* f=std::fopen(path,"w+b");
    if (!f) return 3;
    floats::Random r{0x51b950};
    for (int i=0;i<count;++i) {
        Record source{},target{};
        for (auto& value:source.data) value=r.Next();
        if (i%3==0) source.data[0]=0x7f800ff1;
        if (i%5==0) source.data[1]=0x80000000;
        if (i%7==0) source.data[3]=0xff800051;
        if (i%9==0) source.data[6]=0x7fffffff;
        unsigned type=i%8;
        bool direct=(i%16)>=8;
        std::rewind(f);
        Save(f,source,type,direct);
        long size=std::ftell(f);
        if (size<=0 || size>200) return 4;
        std::rewind(f);
        for (long j=0;j<size;++j) std::printf("%02x",std::fgetc(f));
        std::putchar(' ');
        std::rewind(f);
        Load(f,target,type,direct);
        if (std::ftell(f)!=size) return 5;
        floats::Print(target);
        std::putchar('\n');
    }
    std::fclose(f);
    std::remove(path);
    Finish();
    return 0;
}
} // namespace mathref
