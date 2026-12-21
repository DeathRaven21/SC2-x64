#pragma once
#include "float_fixture.h"
#include <string>

namespace ptx {
using U=std::uint32_t;
inline int misses;
inline void Check(bool ok) { if (!ok) std::abort(); }

inline bool LoadSheet(const char* path,U options,bool fallback) {
    std::printf("L%s %u %d ",path,options,fallback);
    if (!misses) return true;
    --misses;
    return false;
}
inline void ShowLexical(const std::string& text) {
    if (text!="NULL") {
        Check(text.find("[CParticleTexture at 0x")==0 && text.back()==']');
        std::printf("linked ");
    } else std::printf("null ");
}
inline void TraceFile(FILE* f) {
    auto size=std::ftell(f);
    Check(size>=0);
    std::rewind(f);
    for (long i=0;i<size;++i) std::printf("%02x",std::fgetc(f));
    std::putchar(' ');
    std::rewind(f);
}

void Setup();
void Test(FILE*,const char*,unsigned);
void Finish();

inline int Run(int argc,char** argv,const char* path) {
    Setup();
    int count=argc>1 ? std::atoi(argv[1]) : 256;
    auto* f=std::fopen(path,"w+b");
    if (!f) return 2;
    floats::Random r{0x4bb340};
    constexpr unsigned lengths[]{0,1,6,14,15,16,17,31,32,64,255};
    for (int i=0;i<count;++i) {
        std::string name;
        auto n=lengths[i%11];
        for (unsigned j=0;j<n;++j) name+=char('!'+r.Next()%94);
        misses=i%5;
        std::rewind(f);
        Test(f,name.c_str(),unsigned(i)%4);
        std::puts("");
    }
    std::fclose(f);
    std::remove(path);
    Finish();
    return 0;
}
} // namespace ptx
