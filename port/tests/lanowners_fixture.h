#pragma once
#include "lanprovider_fixture.h"

namespace lanowners {
using namespace lanprovider;
using Key=std::uint64_t;
inline void Item(Key key,U id,float when,const std::string& name) {
    std::printf(" %x.%x.%x.%x.%s",U(key>>32),U(key),id,U(when*4),name.c_str());
}
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Host host(i);
        std::printf("%u",i);
        for (U j=0;j<5+i%47;++j) {
            U k=j%7==4?j-1:j;
            U id=Bits(i,j);
            U port=i%3==0?k:i%3==1?65535-k:Bits(i,k)%17;
            Key key=(Key(port)<<32)|Bits(i+3,k);
            host.Emplace(key,id,float(j)/4,"Local discovery game "+std::to_string(id));
        }
        host.Show();
        for (U pass=0;pass<4;++pass) {
            U size=host.Count();
            U first=Bits(i,pass+90)%(size+1);
            U end=first+Bits(i,pass+50)%(size-first+1);
            host.Erase(first,end);
            host.Show();
        }
        host.DropSocket(i%5!=0);
        std::putchar('\n');
    }
    return 0;
}
} // namespace lanowners
