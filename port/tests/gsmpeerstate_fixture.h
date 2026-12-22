#pragma once
#include "gsmreceive_fixture.h"
#include <set>

namespace gsmpeerstate {
using gsmreceive::U;
using gsmreceive::Byte;
using gsmreceive::Check;
using gsmreceive::Bits;

struct Trial {
    U i;
    U Rand(U n) const { return Bits(i,n); }
    bool Attached() const { return i%7!=3; }
    U Host() const { return i%5==0?97:23; }
    U First() const { return (i%13==0)?98:23+i%3; }
    U Second() const { return (i%11==0)?99:23+i/3%3; }
    U Remove() const { return i%6==0?100:23+i/5%3; }
    U Count(U pass) const { return i==0 && pass==0?255:(i+pass*5)%17; }
    U Item(U pass,U j) const { return 23+((i+j*5+pass)%9); }
    U Duration() const { return Rand(123); }
    U Rate() const {
        constexpr U bits[]={0x4399e000,0xbfd00000,0x7f800000,0xff800000,0x7f856743,0x4f000000};
        return i%11<6?bits[i%11]:Rand(311);
    }
};
template<class Host> int Run(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        Trial t{i};
        std::printf("%u",i);
        Host host(t);
        host.Introduce(false);
        host.Introduce(true);
        host.Failure(t.Second());
        host.Announce();
        for (U pass=0;pass<3;++pass) {
            const U id=pass==1?24:25;
            std::vector<Byte> data;
            auto append=[&](U u) {
                for (U bit=0;bit<32;bit+=8) data.push_back(Byte(u>>bit));
            };
            append(id);
            data.push_back(Byte(t.Count(pass)));
            for (U j=0;j<t.Count(pass);++j) append(t.Item(pass,j));
            host.Receive(0x89,data.data(),U(data.size()));
            for (U row:{24,25}) {
                std::printf(" row%u",row);
                for (U key:host.ReadRow(row)) std::printf(".%u",key);
            }
        }
        U sample[]{t.Duration(),t.Rate()};
        host.Receive(0x9c,sample,sizeof sample);
        host.ShowSettings();
        host.NetworkTest(sample);
        host.ShowSettings();

        U failure[]{t.First(),t.Second()};
        host.Receive(0x99,failure,sizeof failure);
        U remove=t.Remove();
        host.Receive(0x88,&remove,sizeof remove);
        host.Receive(0x88,&remove,sizeof remove);
        host.Announce();
        host.ShowPeers();
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmpeerstate
