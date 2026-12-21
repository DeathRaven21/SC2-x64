#pragma once
#include "float_fixture.h"
#include <string>

namespace markerunit {
template<class Record>
int Run(int n,Record record) {
    floats::Random random{0x9db490};
    static constexpr unsigned sizes[]={0,1,14,15,16,17,31,32,64,127};
    auto name=[&](unsigned k) {
        std::string s(sizes[k%10],'.');
        for (auto& ch:s) ch=char('a'+random.Next()%26);
        return s;
    };
    for (int i=0;i<n;++i) {
        auto diffuse=name(i);
        auto normal=name(i/10);
        std::printf("%d ",i);
        record(diffuse,normal);
    }
    return 0;
}
} // namespace markerunit
