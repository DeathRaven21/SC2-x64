#pragma once
#include "float_fixture.h"
#include <initializer_list>

namespace entitycat {
using U=uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Trace(bool rules,bool empty,U begin,U end,U first,const U* words,const U* limit) {
    std::printf("%d%d/%u/%u/%u/",rules,empty,begin,end,first);
    for (;words!=limit;++words) std::printf("%08x",*words);
    std::putchar(' ');
}
template<class Session>
int Run(int argc,char** argv,const char* path) {
    Session::Setup();
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    auto* file=std::fopen(path,"w+b");
    if (!file) return 2;
    floats::Random rng{0x606980};
    for (U i=0;i<n;++i) {
        Session s(i);
        for (U j=0;j<2;++j) {
            const U shift=(i>>j)%6*32;
            U count=(i>>(2*j))%8;
            for (U k=0;k<count;++k) {
                U ordinal=shift+(k ? rng.Next()%320:31);
                s.Add(j,ordinal);
                if (!(k&1)) s.Add(j,ordinal);
            }
            if ((i&7)==7) for (U ordinal:{0,31,32,63,64,193}) s.Add(j,ordinal);
        }
        s.Operations();
        s.Copies();
        std::rewind(file);
        s.Save(file);
        long size=std::ftell(file);
        Check(size>0);
        std::rewind(file);
        for (long k=0;k<size;++k) std::printf("%02x",std::fgetc(file));
        std::putchar(' ');
        std::rewind(file);
        s.Load(file);
        std::putchar('\n');
    }
    std::fclose(file);
    std::remove(path);
    return 0;
}
} // namespace entitycat
