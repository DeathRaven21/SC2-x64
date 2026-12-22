#pragma once
#include "client_fixture.h"

namespace gsmchat {
using U=unsigned;
using Byte=unsigned char;
using clients::Check;
struct Trial {
    U i;
    U Phase() const { return i%5; }
    Byte Channel() const { constexpr Byte c[]={1,2,0,4,255};return c[i/5%5]; }
    bool Wrapper() const { return i/25%2; }
    bool Active() const { return i/50%5!=2; }
    bool HasClients() const { return i/50%5!=3; }
    bool HasManager() const { return Phase()==3 || i/50%5!=4; }
    U Peers() const { return Phase()==3?3:(i/11)%4; }
    U Target() const { return 72+(i/4)%4; }
    Byte Slot(U j) const { return Byte((j*3+i)%5); }
    int Team(U j) const {
        int ours=int((i/7)%5)-1;
        return (j==0 || j==1 || j==4)?ours:(j==2?ours+1:-1);
    }
    std::string PlayerName() const { return i/9%2?"a long name for the local player":"Local"; }
    bool NullText() const { return (Phase()==1 || Phase()==3) && i/4%7==2; }
    std::string Body() const {
        switch (i/3%7) {
        case 0:return {};
        case 1:return "Send reinforcements";
        case 2:return std::string("A\0B",3);
        case 3:return "\xc2\xa1Listos!\n\xe2\x9c\x93";
        case 4:return std::string(64,'z');
        case 5:return std::string(253,'Q');
        default:return "u"+std::to_string(i);
        }
    }
};
inline void Sent(U id,const char* data,U size) {
    std::printf(" peer%u",id);
    clients::Packet(data,size);
}
inline void Request() { std::printf(" clients"); }
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::printf("%u",i);
        {
            Driver d(t);
            auto text=t.Body();
            bool ok=d.Send(t,t.NullText()?nullptr:text.c_str());
            std::printf(" =>%u direct",ok);
            ok=d.Direct(t.Target(),t.NullText()?nullptr:text.c_str());
            std::printf(" =>%u",ok);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmchat
