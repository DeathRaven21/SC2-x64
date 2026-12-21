#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace clientcon {
template<class Driver> int Run(int count) {
    for (int i=0;i<count;++i) {
        Driver d;
        std::printf(" %s %s %.3f",d.Name(),d.Help(),d.Value());
        const char* suffixes[]{""," 0"," -1.5"," 0.125"," 10"," += 11"," *= 2.5"," /= 2"," 50"};
        for (int j=0;j<9;++j) {
            auto command=std::string(i%2 ? "Client_ReceivedBeatDelay" : "client_receivedbeatdelay")+
                         suffixes[(j+i)%9];
            d.Run(command.c_str());
            std::printf(" %.3f",d.Value());
        }
        std::puts("");
    }
    return 0;
}
} // namespace clientcon
