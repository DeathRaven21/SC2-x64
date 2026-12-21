#pragma once
#include "float_fixture.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace udp {
using U=uint32_t;
using Q=uint64_t;
constexpr Q epoch=13370000000000000ULL;
constexpr Q origin=334455667788ULL;
constexpr U socketKey=0x76321;
constexpr U wakeEvent=0x13242;
constexpr U appEvent=0x65432;
constexpr uint16_t localPort=0xa461;
inline Q ticks=origin;
inline U wakes=0,notices=0,messages=0;
inline bool verbose=true;
inline void Check(bool ok,int line) {
    if (!ok) {
        std::fprintf(stderr,"UDP fixture failed at %d\n",line);
        std::abort();
    }
}
#define UDP_CHECK(x) ::udp::Check(!!(x),__LINE__)
template<class... T> inline void Show(char tag,T... values) {
    std::putchar(tag);
    (floats::Print(values),...);
}
inline void Bytes(const char* bytes,unsigned count) {
    Show('b',count);
    if (count) std::fwrite(bytes,1,count,stdout);
}
inline void Received(const char* data,unsigned n) {
    ++messages;
    Show('M',messages);
    Bytes(data,n);
}
inline std::string Payload(U n,U seed) {
    floats::Random r{seed|1};
    std::string value(n,0);
    for (char& c:value) c=char(r.Next()%(seed%3?21:256));
    return value;
}
inline std::string Frame(U type,const std::string& payload) {
    const U size=U(payload.size())+3;
    return std::string{char(type),char(size),char(size>>8)}+payload;
}
inline void Logging(const char* text) {
    if (!verbose) return;
    // Only the process-local object address differs in a connection dump.
    std::string message(text);
    auto marker=message.find(" 0x");
    if (marker!=std::string::npos && message.find("CNetUDP")!=std::string::npos)
        message.replace(marker+3,8,"00000000");
    std::printf("[%s]",message.c_str());
}
struct Control {
    U state=3,sequence=1,dataSequence=0,remoteExpected=0,expected=0,mask=0,ack=0;
    Q send=0,receive=epoch,activity=epoch,deadline=0;
    std::array<char,64> nonces{};
};
inline unsigned submitted=0,counts[9]{};
inline int sendResult=0;
inline U protocol=2;
inline int Submit(U key,const char* bytes,int n,U ip,uint16_t port) {
    UDP_CHECK(key==socketKey && n>0 && n<=1202);
    Show('S',ip,U(port));
    Bytes(bytes,n);
    unsigned kind=uint8_t(bytes[(protocol==3 && !bytes[0])?2:0]);
    UDP_CHECK(kind<=8);
    ++counts[kind];
    ++submitted;
    return sendResult==0?n:sendResult;
}
inline void Reset() {
    ticks=origin;
    wakes=notices=messages=0;
    sendResult=0;
}
inline void Done() {
    Show('E',wakes,notices,messages);
    std::putchar('\n');
}
} // namespace udp
