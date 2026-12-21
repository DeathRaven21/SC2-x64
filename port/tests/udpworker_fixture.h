#pragma once
#include "udpreceive_fixture.h"
#include "udplog_fixture.h"
#include <fcntl.h>
#include <io.h>

namespace udp {
namespace worker {
inline U test=0,waits=0,resets=0,sockets=0,registrations=0,started=0;
inline uint16_t bindPort=0;
inline constexpr U remoteAddress=0x7f001234;
inline constexpr uint16_t remotePort=62016;
inline bool stopping=false,logEnabled=false;
inline U Mode() { return test%16; }
inline bool ProviderPresent() { return (test&3)!=0; }
inline bool ProviderDies() { return (test&3)==2; }

inline int Startup(uint16_t version) {
    UDP_CHECK(version==0x101);
    Show('i',U(version));
    return Mode()==0?1:0;
}
inline int LastError() { return (Mode()<4)?10048:10035; }
inline bool Socket(int family,int type,int protocolNumber) {
    UDP_CHECK(family==2 && type==2 && protocolNumber==17);
    Show('s',family,type,protocolNumber);
    return Mode()!=1;
}
inline int Nonblocking(uintptr_t socket,bool on) {
    UDP_CHECK(socket==socketKey && on);
    std::putchar('b');
    return Mode()==2?-1:0;
}
inline int Bind(uintptr_t socket,U ip,uint16_t port) {
    UDP_CHECK(socket==socketKey && !ip && port==bindPort);
    Show('B',U(port));
    return Mode()==3?-1:0;
}
inline int CloseSocket(uintptr_t socket) {
    UDP_CHECK(socket==socketKey && ++sockets==1);
    std::putchar('x');
    return 0;
}
inline int Select(uintptr_t socket,void* key,int flags) {
    UDP_CHECK(socket==socketKey && uintptr_t(key)==wakeEvent && flags==3);
    Show('q',flags);
    return Mode()==4?-1:0;
}
inline U CreateEvent() {
    std::putchar('E');
    return wakeEvent;
}
inline void Priority(const char* name,int priority) {
    UDP_CHECK(priority==2);
    std::printf("worker(%s,%d)",name,priority);
}
inline void Registration(uint16_t port,bool live) {
    UDP_CHECK(ProviderPresent() && port==localPort);
    UDP_CHECK(live==(registrations==0));
    ++registrations;
    Show('n',U(port),U(live));
}
inline int SendTo(U key,const char* data,int count,U ip,uint16_t port) {
    int result=Submit(key,data,count,ip,port);
    if (uint8_t(data[0])==0 && ip==remoteAddress && port==remotePort && test%3!=0) {
        UDP_CHECK(count==60);
        auto reply=Hello(true,epoch,0,10,test);
        std::memcpy(reply.data()+7,data+5,2);
        std::memcpy(reply.data()+60,data+28,32);
        Add(ip,port,reply);
    } else if (uint8_t(data[0])==4) {
        uint16_t seq,number;
        std::memcpy(&seq,data+5,2);
        std::memcpy(&number,data+9,2);
        Add(ip,port,Wire(5,11,0,"",seq,uint16_t(number+1)));
    }
    return result;
}
inline void OnWait(U delay);
} // namespace worker
} // namespace udp
