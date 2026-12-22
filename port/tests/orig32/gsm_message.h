#pragma once
#include "gsm_player.h"

namespace gsmplayer {
struct Message {
    char *start,*end,*capacity,*original;
    char buffer[64];
    U received=0; // 0x4a9440 resets the reader counter after the message.
    Message(U type,U size=0) { Call(0x4a93a0,{},{P(this),type,size}); }
    ~Message() { Call(0x4a9440,{0,0,0,0,P(this)}); }
    Message(const Message&)=delete;
    U Size() const { return U(end-start); }
};
struct MessageStream {
    U* slots;
    char *readStart,*readPos,*readEnd,*writeStart,*writePos,*writeEnd;
    Message* message;

    MessageStream(Message& msg,bool readOnly) {
        Call(readOnly?0x4a4070:0x4a3fe0,{P(this),P(&msg)});
        Check(P(slots)==0x13424b0 && message==&msg);
    }
    ~MessageStream() {
        if (writeStart) Call(slots[0],{0,P(this)},{0});
        else Call(0x4a4060,{P(this)});
    }
    void Write(U player) { Call(0xae56c0,{player},{P(this)}); }
};
struct ReadPlayer {
    U fields[41]{};
    explicit ReadPlayer(MessageStream& stream) {
        U ref=P(&stream);
        Check(Call(0xae5b50,{0,P(&ref)},{P(this)})==P(this));
    }
    ~ReadPlayer() { Call(0xa7c6f0,{},{P(this)}); }
    ReadPlayer(const ReadPlayer&)=delete;
};
} // namespace gsmplayer
