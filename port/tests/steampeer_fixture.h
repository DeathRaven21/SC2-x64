#pragma once
#include "float_fixture.h"
#include <array>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace peers {
using U=uint32_t;
using Q=uint64_t;
static Q ticks;
static unsigned wakes,queries,delivered;
static bool dumping,logging;
static U logMode,logWrites;
static U address;
static uint16_t port;
static bool available,canSend;
static U packets;
static U notifications,received,queued,position;
struct Datagram { Q id; std::string wire; bool ok; };
static std::vector<Datagram> inbound;
static std::array<U,8> kinds{};
static constexpr Q epoch=13370000000000000ULL;
static constexpr Q origin=12345123451234ULL;
static constexpr U event=0x23456;
static void Verify(bool ok,int line) {
    if (ok) return;
    std::fprintf(stderr,"steampeer check failed at line %u\n",line);
    std::abort();
}
#define Expect(x) ::peers::Verify(!!(x),__LINE__)
template<class... Args> static void Show(char c,Args... args) {
    std::putchar(c);
    (floats::Print(args),...);
}
static void Data(const char* p,unsigned size) {
    Show('b',size);
    if (size) std::fwrite(p,1,size,stdout);
}
static void Line(std::string s) {
    // Process-local addresses differ between the two runs.
    auto marker=s.find(" 0x");
    if (marker!=std::string::npos && s.find("CNetSteam")!=std::string::npos)
        s.replace(marker+3,8,"00000000");
    Data(s.data(),U(s.size()));
}
static void* LogHandle() { return reinterpret_cast<void*>(0x15643); }
static const char* LogTemp() { return logMode==1 ? nullptr : "local"; }
static int LogHostname(char* dest,int cap) {
    Expect(cap==256);
    if (logMode==2) return -1;
    std::memcpy(dest,"unit",5);
    return 0;
}
static void* LogOpen(const char* path,const char* mode) {
    Expect(std::string(path)=="local\\unit-0.pktlog" && std::string(mode)=="ab");
    Line(path);
    return logMode==3 ? nullptr : LogHandle();
}
static void LogWrite(void* h,const void* data,U size,U count) {
    Expect(h==LogHandle());
    ++logWrites;
    Show('L',size,count);
    Data(static_cast<const char*>(data),size*count);
}
static void LogClose(void* h) {
    Expect(h==LogHandle());
    std::putchar('C');
}
static std::string Payload(U n,U seed) {
    std::string data(n,0);
    floats::Random rng{seed|1};
    for (U i=0;i<n;++i) data[i]=char(rng.Next()%(seed%3 ? 11 : 256));
    return data;
}
static std::string Frame(U type,const std::string& payload) {
    U length=3+U(payload.size());
    std::string data{char(type),char(length),char(length>>8)};
    data+=payload;
    return data;
}
static void OnMessage(const char* p,U n) {
    ++delivered;
    Data(p,n);
}
static bool Transmit(Q id,const char* data,unsigned size) {
    Expect(size>=15 && size<=1200 && uint8_t(data[0])<8);
    Expect(U(uint8_t(data[13]))+256u*uint8_t(data[14])==size-15);
    ++packets;
    ++kinds[unsigned(data[0])];
    Show('Z',id);
    Data(data,size);
    return canSend;
}
static bool HasPacket(U& n) {
    if (position==inbound.size()) return false;
    n=U(inbound[position].wire.size());
    return true;
}
static bool ReceivePacket(Q& id,char* dest,U cap,U& size) {
    Expect(cap==1198 && position<inbound.size());
    auto& packet=inbound[position++];
    if (!packet.ok) return false;
    size=U(packet.wire.size());
    Expect(size<=cap);
    id=packet.id;
    std::memcpy(dest,packet.wire.data(),size);
    ++received;
    return true;
}
static void AddPacket(Q id,const std::string& s,bool ok=true) {
    inbound.push_back({id,s,ok});
    ++queued;
}
template<class T> static void Put(std::string& s,U offset,T t) {
    Expect(offset+sizeof(T)<=s.size());
    std::memcpy(s.data()+offset,&t,sizeof(T));
}
static std::string Wire(U type,U seq,U data=0,const std::string& body="",
                        U ack=0,U expected=0,U mask=0) {
    std::string s(15,0);
    s[0]=char(type);
    Put(s,1,mask);
    Put(s,5,uint16_t(seq));
    Put(s,7,uint16_t(ack));
    Put(s,9,uint16_t(data));
    Put(s,11,uint16_t(expected));
    Put(s,13,uint16_t(body.size()));
    return s+body;
}
static std::string Hello(bool answer,Q stamp,U compression,U seq,U seed) {
    std::string body(answer ? 77 : 45,0);
    Put(body,0,U(14));
    Put(body,4,stamp);
    body[12]=char(compression);
    auto nonce=Payload(32,seed);
    std::memcpy(body.data()+13,nonce.data(),32);
    return Wire(answer,seq,0,body,1);
}
static std::string DeflateStored(const std::string& data) {
    std::string block(5,0);
    block[0]=1;
    Put(block,1,uint16_t(data.size()));
    Put(block,3,uint16_t(~data.size()));
    return block+data;
}
struct Control {
    U state,sequence,dataSequence,expected,remoteExpected,mask,ack;
    Q receive,send,activity,deadline;
    std::array<char,64> nonces;
};
static bool Query(Q id) {
    ++queries;
    Show('Q',id);
    return available;
}
} // namespace peers
