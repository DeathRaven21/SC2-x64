#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace blipsnapshot {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Out(U value) { std::printf(" %x",value); }
inline U Bits(float value) { U u;std::memcpy(&u,&value,4);return u; }

struct Sample {
    U word;
    float Value(U j) const { return float(int((word>>(j*6))&511)-128)*.125f; }
    U Flag(U j) const { return (word>>j)&1; }
    U Count() const { return (word>>5)%14; }
    U Id(U j) const { return word+j*0xfae021dbu; }
    static Sample Make(U i,U j) { return {0xfd81de29u*i+0xe8fe95a7u*j}; }
};

template<class Host> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Host host;
        U n=i%5;
        host.Seed(Sample::Make(i,0),n,(i&1)?20:n);
        host.Show();
        for (U j=1;j<=6;++j) {
            auto item=Sample::Make(i,j);
            const U at=j==1?0:j==2?n:item.word%(n+1);
            const U source=!n || j<3 || item.Flag(5)?n:(item.word>>4)%n;
            host.Insert(item,at,source);
            ++n;
        }
        host.Show();
        host.End();
        std::puts("");
    }
    return 0;
}
} // namespace blipsnapshot
