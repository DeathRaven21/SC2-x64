#pragma once
#include "gsmmsg_fixture.h"

namespace gsmreceive {
using gsmplayer::U;
using gsmplayer::Check;
using gsmplayer::Bits;
using Byte=unsigned char;

struct Trial {
    U i;
    U Index() const { return i/16; }
    Byte Type() const {
        constexpr Byte types[]={0x8a,0x8d,0x8e,0x8f,0x90,0x91,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x9a,0x9b,0x8c};
        return types[i%16];
    }
    U Mode() const { return Index()%4; }
    U Seed() const { return Bits(i+Index()*19,777); }
    bool Attached() const { return Type()==0x95 || Index()%5!=0; }
    bool Hosting() const { return Seed()&0x10; }
    bool Provider() const { return Seed()&0x20; }
    bool Human() const { return Seed()&0x40; }
    U Source() const { return (Seed()>>8)%3+23; }
    U Slot() const { return (Seed()>>12)&1; }
    U Id() const { return 23+Slot(); }
    U Reason() const { return Bits(78,i); }
    Byte ByteArg() const { return Byte(Seed()>>19); }
    std::string Line() const { return gsmplayer::PacketString(Index(),0x40); }
    U Option(bool update) const { return (update?Seed():i)^0xd0f39ab6; }
    template<class Write> void Tail(Write write) const {
        switch (Type()) {
        case 0x8a:
            write(ByteArg());
            for (Byte b:Line()) write(b);
            write(0);
            break;
        case 0x8f:write(ByteArg());break;
        case 0x91:case 0x93:
        case 0x8e:case 0x90:case 0x92:case 0x94:case 0x9b: {
            U value=(Type()==0x91 || Type()==0x93)?Source():Reason();
            for (unsigned j=0;j<32;j+=8) write(Byte(value>>j));
            break;
        }
        }
    }
    bool Player() const {
        switch (Type()) {
        case 0x8a:case 0x8d:case 0x8e:case 0x8f:case 0x91:case 0x96:case 0x97:case 0x9a:return true;
        default:return false;
        }
    }
};
inline void Sent(const char* bytes,U count) {
    std::printf(" sent");
    for (U i=0;i<count;++i) std::printf("%02x",Byte(bytes[i]));
}
inline void Slot(U id,U team,bool ready,bool final) {
    std::printf(" %u.%u.%u.%u",id,team,ready,final);
}
inline void Chat(U id,U channel,const char* text) {
    std::printf(" chat%u.%u.",id,channel);
    if (text) for (auto p=text;*p;++p) std::printf("%02x",Byte(*p));
}

template<class Host> int Run(int argc,char** argv) {
    unsigned count=argc>1?std::atoi(argv[1]):1024;
    for (unsigned i=0;i<count;++i) {
        anires::sequence=i;
        Trial t{i};
        std::printf("%u %x",i,t.Type());
        Host host(t);
        host.Process(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmreceive
