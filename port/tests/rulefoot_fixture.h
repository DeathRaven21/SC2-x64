#pragma once
#include "float_fixture.h"
#include <string>
#include <fcntl.h>
#include <io.h>
#include "blueprint_data.h"

namespace rulefoot {
using U=std::uint32_t;
struct Data {
    std::uint8_t x,z,caps,flags;
    float slope,minimum,maximum;
};
static_assert(sizeof(Data)==16);
template<class Fixture> int Run(int argc,char** argv) {
    Fixture f;
    if (argc>1 && std::string_view(argv[1])=="--input") {
        _setmode(_fileno(stdin),_O_BINARY);
        std::string path,kind;
        if (!bpdata::Read(stdin,f.vm.Get(),path,kind) || kind!="SpecFootprints") return 4;
        f.SetInput();
        f.Apply("SpecFootprints(input)");
        f.Print();
        for (unsigned c=0;c<32;++c)
            for (unsigned x=0;x<16;++x)
                for (unsigned z=0;z<16;++z) {
                    Data query{std::uint8_t(x),std::uint8_t(z),std::uint8_t(c),0,0,0,0};
                    std::printf("%d ",f.Find(query,nullptr));
                }
        return 0;
    }
    int n=argc>1 ? std::atoi(argv[1]) : 256;
    floats::Random random{0x5acf00};
    for (int t=0;t<n;++t) {
        f.Clear();
        f.Apply("SpecFootprints() SpecFootprints(nil) SpecFootprints {}");
        std::printf("%d ",f.Find({1,3,1,0,0,0,0},nullptr));
        f.Apply("SpecFootprints {{Name='a',SizeX=2,SizeZ=4,Caps=1,MaxWaterDepth=7.5},"
                "{Name='A',SizeX=4,SizeZ=2,Caps=1,MinWaterDepth=-45,Flags=257},"
                "{Name='a',SizeX=3,SizeZ=3,Caps=1,MinWaterDepth=false,Flags=false}}");
        std::printf("%d %d ",f.Find({3,3,1,128,9,9,9},"A"),f.Find({4,2,1,0,0,0,0},nullptr));
        std::string input="SpecFootprints {";
        int count=int(random.Next()%12);
        for (int i=0;i<count;++i) {
            input+="{Name='long_footprint_name_"+std::to_string(random.Next()%8);
            input+="',SizeX='"+std::to_string(int(random.Next()%700)-280)+".75',SizeZ="+std::to_string(random.Next()%256);
            input+=",Caps="+std::to_string(random.Next()%5)+",MaxSlope=0.125,MinWaterDepth=false,MaxWaterDepth='-6.5',Flags=-2},";
        }
        f.Apply(input+"}");
        f.Print();
        for (int i=0;i<12;++i) {
            Data q{std::uint8_t(random.Next()),std::uint8_t(random.Next()),std::uint8_t(random.Next()%6),0,0,0,0};
            std::printf("%d ",f.Find(q,i&1 ? "other" : nullptr));
        }
        std::putchar('\n');
    }
    return 0;
}
}
