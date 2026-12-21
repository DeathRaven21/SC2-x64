#pragma once
#include "bdf.h"
#include "../terrainview_fixture.h"

namespace terrainview {
struct Asset {
    U header[5]{},instance[12]{};
    std::vector<std::string> preloads{"sentinel"};
    const U* gpu;
    U count;
    explicit Asset(File& file) {
        std::memcpy(header,file.Data(0),20);
        count=header[1];
        Check(count && count==header[3] && count<4096);
        gpu=reinterpret_cast<const U*>(file.Data(1));
        // Reserve enough x86 std::string slots for every texture request.
        std::vector<std::array<U,7>> storage(16*count);
        const U begin=P(storage.data());
        U list[4]{0,begin,begin,begin+28*U(storage.size())};
        Check(Call(0xa12ec0,{0,0,P(gpu)},{P(instance),P(header),P(list)})==P(instance));
        Check(list[1]==begin && list[2]<=list[3]);
        for (U p=begin;p<list[2];p+=28) {
            auto* s=reinterpret_cast<U*>(p);
            preloads.emplace_back(reinterpret_cast<const char*>(s[6]<16?p+4:s[1]),s[5]);
            Call(0x4034a0,{0,p});
        }
    }
    ~Asset() {
        Call(0xa130d0,{},{P(instance)});
    }
};
} // namespace terrainview
