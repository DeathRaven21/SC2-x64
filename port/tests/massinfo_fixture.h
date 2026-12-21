#pragma once
#include "float_fixture.h"
#include <array>
#include <vector>

namespace massinfo {
using U=uint32_t;
using Data=std::array<U,3>;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"massinfo:%d\n",line);
        std::abort();
    }
}

template<class Driver> int Run(int argc,char** argv,const char* path) {
    Driver::Setup();
    FILE* file=std::fopen(path,"w+b");
    if (!file) return 2;
    floats::Random rng{0x63daf0};
    U n=argc>1 ? U(std::atoi(argv[1])) : 256;
    for (U trial=0;trial<n;++trial) {
        Data input{rng.Next(),rng.Next(),rng.Next()};
        if (trial%5==0) input={0x7f801111,0xff801111,0x7f800001};
        std::rewind(file);
        Driver::Save(file,input);
        long length=std::ftell(file);
        Check(length>0);
        std::rewind(file);
        for (long i=0;i<length;++i) std::printf("%02x",std::fgetc(file));
        std::rewind(file);
        Driver::Load(file);
        Check(std::ftell(file)==length);
        U size=trial<48 ? trial : rng.Next()%240;
        Driver list(trial%2 ? size+4 : 0);
        for (U i=0;i<size;++i) {
            float score=rng.Value();
            switch (trial%7) {
                case 0: score=0; break;
                case 1: score=float(size-i); break;
                case 2: score=float(i); break;
                case 3: score=float(rng.Next()%5); break;
                case 4: score=i%4 ? 1.f : -2.5f; break;
                case 5: if (i%13==0) score=floats::FromBits(0x7fc00123); break;
            }
            Data item{floats::Bits(float(i)),floats::Bits(rng.Value()),floats::Bits(score)};
            list.Add(i==0 || rng.Next()%3 ? i : rng.Next()%i,item,i%5!=1);
        }
        list.Sort(trial%8==2 ? 0 : trial%8==5 ? 1 : int(size));
        list.Dump(size);
        std::puts("");
    }
    std::fclose(file);
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace massinfo
