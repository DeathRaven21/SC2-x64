#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>

namespace gsmpeertest {
using U=unsigned;
using Byte=unsigned char;
inline void Check(bool good,int line=__builtin_LINE()) {
    if (!good) { std::fprintf(stderr,"gsmpeers %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    U Mode() const { return i%5; }
    U Count() const { return (i/5)%3==0?0:(i/5)%3==1?1:3; }
    U Host() const { return 11+(i/3)%4; }
    U Target() const { return 11+(i/7)%4; }
    U Source() const { return i*0x171113u+43; }
    U Reason() const { return 1u<<((i/11)%16); }
};
inline void Sent(U id,const void* data,U n) {
    const char* digits="0123456789abcdef";
    auto* p=static_cast<const Byte*>(data);
    std::string text(2*n,'0');
    for (U j=0;j<n;++j) {
        text[2*j]=digits[p[j]>>4];
        text[2*j+1]=digits[p[j]&15];
    }
    std::printf(" %u:%s",id,text.c_str());
}
template<class Client> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Client test(Trial{i});
        for (U n=0;n<7;++n) std::printf(" r%d",test.Step(n));
        test.Show();
        std::putchar('\n');
        if (i<16) std::fflush(stdout);
    }
    return 0;
}
} // namespace gsmpeertest
