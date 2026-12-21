#pragma once
#include "float_fixture.h"
#include <string>

namespace ruledigest {
using U=std::uint32_t;
struct Record { std::string name; float zoom,scale; int sort; bool shadow; };
template<class Driver> int Run(int n) {
    Driver::Setup();
    floats::Random random{0x5b7070};
    for (int i=0;i<n;++i) {
        Driver d;
        for (int j=0;j<i%7;++j) {
            const auto prefix=j&1 ? "/meshes/objects/example-" : "id";
            d.Add({prefix+std::to_string(random.Next()),float(j)/8,1.f+float(i%8)/4,int(random.Next()),bool(random.Next()&1)});
        }
        for (unsigned map=0;map<4;++map) d.Populate(map,random.Next()%16);
        d.Footprints(i%3);
        const bool verbose=i%2==0;
        std::string text;
        auto hash=d.Checksum(verbose ? &text : nullptr);
        std::printf("%s %u\n%s",hash.c_str(),unsigned(text.size()),text.c_str());
    }
    Driver::Finish();
    return 0;
}
}
