#pragma once
#include "float_fixture.h"
#include <array>

namespace coordsreflect {
using U=uint32_t;
using Words=std::array<U,22>;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Describe(const char* name,int size,int version) {
    std::printf("%s %d %d\n",name,size,version);
}
inline void Field(const char* name,const char* type,int offset,int flags,bool doc) {
    std::printf("%s %s %d %d %d\n",name,type,offset,flags,doc);
}

template<class Session>
int Run(int argc,char** argv,const char* path) {
    Session::Setup();
    U n=argc>1?U(std::atoi(argv[1])):512;
    auto* file=std::fopen(path,"w+b");
    if (!file) return 2;
    floats::Random rng{0x543940};
    for (U i=0;i<n;++i) {
        Words input;
        for (auto& v:input) v=rng.Next();
        if (i%3==0) {
            input[0]=0x7f800123;
            input[1]=0xff800001;
            input[2]=0x80007fff;
            input[11]=i%32;
            input[16]=0x7fe00022;
            input[19]=0x80000000;
            input[20]=0xffbbbeef;
        }
        if (i%7==0) input={};
        std::rewind(file);
        Session::Save(file,input);
        long size=std::ftell(file);
        Check(size>0);
        std::rewind(file);
        for (long j=0;j<size;++j) std::printf("%02x",std::fgetc(file));
        std::putchar(' ');
        std::rewind(file);
        Session::Load(file);
        Check(std::ftell(file)==size);
        std::putchar('\n');
    }
    std::fclose(file);
    std::remove(path);
    Session::Finish();
    return 0;
}
} // namespace coordsreflect
