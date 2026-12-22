#pragma once
#include "gsm_adapter.h"

namespace gsmadapter32 {
struct Peer {
    U vt,head[258],id;
    Peer() { Call(0x4a4220,{0,0,P(head)}); }
    ~Peer() { Call(0x4a4260,{0,0,0,0,P(head)}); }
    bool Registered(U op) const { return head[2+op]==link; }
    void Pending(unsigned long long timestamp,U uid,bool withId) {
        Call(0x4a4330,{P(head)},{110,120,link});
        U nil=Field(0xb0),peer=P(this);
        U node=Call(0xaf4370,{},{nil,Word(nil+4),P(&peer)});
        Call(0xaf43b0,{0,link+0xac});
        Word(nil+4)=node;
        Word(Word(node+4))=node;
        U out[2]{},pair[4]={peer,0,U(timestamp),U(timestamp>>32)};
        Check(Call(0xaf1c90,{link+0xb8},{P(out),P(pair)})==P(out) && (out[1]&255));
        if (withId) {
            pair[1]=uid;
            Check(Call(0xaf2170,{link+0xc4},{P(out),P(pair)})==P(out) && (out[1]&255));
        }
    }
    bool Timed(unsigned long long expected) const {
        U out=0,peer=P(this);
        Call(0xaf20a0,{P(&out),link+0xb8},{P(&peer)});
        if (out==Field(0xbc)) return false;
        Check(Word(out+24)==U(expected) && Word(out+28)==U(expected>>32));
        return true;
    }
    bool Identified(U expected) const {
        U out=0,peer=P(this);
        Call(0xaf22c0,{P(&out),link+0xc4},{P(&peer)});
        if (out==Field(0xc8)) return false;
        Check(Word(out+16)==expected);
        return true;
    }
    void Deliver(gsmplayer::Message& message) {
        if (Registered(ByteAt(message)))
            Check(Call(0x4a44a0,{P(&message),0,P(head)})&255);
        else Adapter::Dispatch(message,P(this));
    }
private:
    static unsigned char ByteAt(const gsmplayer::Message& msg) {
        return static_cast<unsigned char>(msg.start[0]);
    }
};
} // namespace gsmadapter32
