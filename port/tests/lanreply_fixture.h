#pragma once
#include "lanprovider_fixture.h"
#include <array>

namespace lanreply {
using namespace lanprovider;
struct Reply {
    Trial sample;
    U j;
    U Serial() const { return sample.i*37+j; }
    U Kind() const { return j<3?0:j<7?j-2:(j+sample.i)%9; }
    U IP() const { return sample.Address()^(Kind()>=4?Bits(Serial(),91):0U); }
    unsigned short Port() const {
        return static_cast<unsigned short>(sample.Port()+(Kind()==4?1:Kind()>=5?Serial():0));
    }
    unsigned short GamePort() const { return static_cast<unsigned short>(sample.GamePort()+j*2); }
    unsigned short Advertised() const { return static_cast<unsigned short>(GamePort()+913); }
    std::string Name() const { return "Simulated game "+std::to_string(Serial()); }
    std::string Option() const { return "test"+std::to_string(Bits(Serial(),21)); }
    std::array<unsigned char,5> Header() const {
        return {static_cast<unsigned char>(Kind()==1?11:12),static_cast<unsigned char>(Kind()==2?9:2),
                static_cast<unsigned char>(sample.Type()+(Kind()==3)),static_cast<unsigned char>(Advertised()),
                static_cast<unsigned char>(Advertised()>>8)};
    }
};
inline void Game(U ip,U port,U serial,U options,const std::string& name) {
    std::printf(" game%x:%u.%u.%u.%s",ip,port,serial,options,name.c_str());
}
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        {
            Trial t{i};
            Host host(t);
            host.Listen();
            for (U j=0;j<12+i%11;++j) host.Feed({t,j});
            host.Games();
            host.Stop();
            host.Listen();
            host.Feed({t,0});
            host.Games();
            host.Close();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace lanreply
