#pragma once
#include "float_fixture.h"
#include <string>

namespace footprintbp {
using U=uint32_t;
struct Data { U shape; float slope,minimum; U spare; };
struct Item { Data data; std::string name; int index; };
void Setup();
void Finish();
void Save(FILE*,const Item*,unsigned n,bool);
void Read(FILE*,bool);
inline void Trace(const Data& p,const char* name,int index) {
    floats::Print(p);
    std::printf("%s.%d ",name,index);
}
inline int Run(int argc,char** argv,const char* path) {
    Setup();
    int n=argc>1 ? std::atoi(argv[1]) : 256;
    auto* file=std::fopen(path,"w+b");
    if (!file) return 3;
    floats::Random rng{0x566a70};
    for (int i=0;i<n;++i) {
        Item items[13];
        unsigned count=rng.Next()%14;
        for (unsigned j=0;j<count;++j) {
            std::string name=j%2 ? "named" : "expansive_footprint_";
            items[j]={{rng.Next(),rng.Value(),rng.Value(),rng.Next()},name+std::to_string(j),int(rng.Next())};
        }
        std::rewind(file);
        Save(file,items,count,i%2);
        long size=std::ftell(file);
        if (size<4 || size>4096) return 4;
        std::rewind(file);
        for (long j=0;j<size;++j) std::printf("%02x",std::fgetc(file));
        std::putchar(' ');
        std::rewind(file);
        Read(file,i%2);
        if (std::ftell(file)!=size) return 5;
        std::putchar('\n');
    }
    std::fclose(file);
    std::remove(path);
    Finish();
    return 0;
}
} // namespace footprintbp
