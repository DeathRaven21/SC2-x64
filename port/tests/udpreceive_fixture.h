#pragma once
#include "udp_fixture.h"

namespace udp {
struct Inbound {
    U ip;
    uint16_t port;
    std::string wire;
};
inline std::vector<Inbound> pending;
inline U position=0,receivedPackets=0;
inline int receiveError=10035;
inline void Add(U ip,uint16_t port,const std::string& bytes) {
    if (protocol==3) pending.push_back({ip,port,std::string("\0\xff",2)+bytes});
    else pending.push_back({ip,port,bytes});
}
inline int ReadInbound(U key,char* dest,int capacity,U& ip,uint16_t& port) {
    UDP_CHECK(key==socketKey && capacity==1200);
    if (position>=pending.size()) return -1;
    auto& next=pending[position++];
    ip=next.ip;
    port=next.port;
    UDP_CHECK(next.wire.size()<=size_t(capacity));
    std::memcpy(dest,next.wire.data(),next.wire.size());
    ++receivedPackets;
    return int(next.wire.size());
}
inline void AfterInbound() {
    UDP_CHECK(position==pending.size());
    pending.clear();
    position=0;
    receiveError=10035;
}
template<class T> inline void Put(std::string& s,U offset,T t) {
    UDP_CHECK(offset+sizeof(T)<=s.size());
    std::memcpy(s.data()+offset,&t,sizeof(T));
}
inline std::string Wire(U type,U seq,U data=0,const std::string& body="",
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
inline std::string Hello(bool answer,Q stamp,U compression,U seq,U seed) {
    std::string body(answer ? 77 : 45,0);
    Put(body,0,U(3));
    Put(body,4,stamp);
    body[12]=char(compression);
    auto nonce=Payload(32,seed);
    std::memcpy(body.data()+13,nonce.data(),32);
    return Wire(answer,seq,0,body,1);
}
inline std::string DeflateStored(const std::string& data) {
    std::string block(5,0);
    block[0]=1;
    Put(block,1,uint16_t(data.size()));
    Put(block,3,uint16_t(~data.size()));
    return block+data;
}
} // namespace udp
