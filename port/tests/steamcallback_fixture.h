#pragma once
#include "gamefinder_fixture.h"

namespace steamcallback {
using gamefinder::U;
using gamefinder::Id;
using gamefinder::Wide;
using gamefinder::Check;
enum Slot { Players,Connected,Disconnected,Created,Entered,Data,Invite };
inline void Watch(U event,U size,bool server,Id request,bool active) {
    std::printf(" %c%u.%u.%u.%llx",active?'+':'-',event,size,U(server),Wide(request));
}
inline void Dispatch(char type,Id lobby,Id other) {
    std::printf(" %c%llx.%llx",type,Wide(lobby),Wide(other));
}
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        {
            Host host;
            alignas(8) U words[6]{};
            for (U j=0;j<6;++j) words[j]=gsmreceive::Bits(i,j);
            words[0]=(words[0]&~255u)|(i%4?1:0);
            words[4]=i%4;
            Id key=(Id(words[3])<<32)|words[2]|1;
            for (auto event:{Connected,Disconnected,Invite}) {
                if (i%2) host.Register(event);
                host.Run(event,words,false,false,0);
                host.Run(event,words,true,true,key);
            }
            for (auto event:{Players,Created,Entered,Data}) {
                auto* data=event==Players && i%7==3?nullptr:words;
                host.Set(event,key);
                host.Set(event,key+3);
                host.Run(event,data,true,true,key);
                Check(host.Request(event)==key+3);
                host.Run(event,data,true,bool(i&2),key+3);
                Check(!host.Request(event));
                host.Set(event,key);
                host.Run(event,data,false,false,0);
                Check(!host.Request(event));
                host.Set(event,key-1);
                if (i%3==1) host.Set(event,0);
            }
            host.Flush();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamcallback
