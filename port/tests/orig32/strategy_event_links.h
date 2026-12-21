#pragma once
#include "strategy_archive.h"

namespace strategy32::events {
inline U event,response,eventPtr,responsePtr,eventList,responseList,eventMap;
inline void Register() {
    for (U f:{0x1084600,0x10846a0,0x10847e0,0x1084800,0x1084820,0xb661b0}) Call(f);
    event=Lookup(0x1565820);
    response=Lookup(0x1565844);
    eventPtr=Call(0x938460);
    responsePtr=Call(0x938500);
    eventList=Lookup(0x15658c0);
    responseList=Lookup(0x1565a48);
    eventMap=Lookup(0x1565950);
}
inline void Finish() {
    for (U f:{0x10b75e0,0x10b7610,0x10b7490,0x10b74c0,0x10b74f0,0x10b7520,0x10b7580,0x10b7640,0x10b76a0,0x10b7700,0x10b7310,0x10b7250}) Call(f);
}

struct Index {
    U pad=0,head=0,count=0;
    U Addr() { return P(this); }
    Index() {
        head=Call(0x93a630);
        Word(head)=Word(head+4)=Word(head+8)=head;
        *reinterpret_cast<unsigned char*>(head+0x21)=1;
    }
    ~Index() {
        Call(0x937c90,{0,Addr()},{Word(head+4)});
        Call(0xbbc8a0,{},{head});
    }
};
} // namespace strategy32::events
