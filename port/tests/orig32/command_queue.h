#pragma once
#include "command_list.h"
#include "unit_command.h"
#include "unit_runtime.h"
#include "../cmdqueue_fixture.h"

namespace cmdqueue32 {
using namespace cmdlist32;
inline U status,channel,listener,queueType,immediateType,unitType;
inline void RegisterQueues(bool taskBase=true) {
    RegisterList();
    unit32::RegisterUnits(false,taskBase);
    cmd32::RegisterCommand();
    for (U f:{0x107cd00,0x107cd20,0x107cd60,0x107cd90,0x107d050,0x107d070,
              0x107d090,0x107d0c0,0x107d100,0x107d3c0,0x107d3e0}) Call(f);
}
inline void FindQueues() {
    FindList();
    status=Lookup(0x1558458);
    channel=Lookup(0x1558488);
    listener=Lookup(0x1541ff4);
    queueType=Lookup(0x1542034);
    immediateType=Lookup(0x154205c);
    unitType=Lookup(0x1541984);
    Check(status==0x18e24a8 && channel==0x193a7e0 && listener==0x193a778 &&
          queueType==0x18e2520 && immediateType==0x18e23a8 && unitType);
}
inline void EndQueues() {
    for (U f:{0x10af670,0x10af640,0x10af610,0x10af570,0x10af540,0x10af510,0x10af6a0,
              0x10af6d0,0x10af700,0x10af760,0x10af5b0,0x10af5a0,0x10af4b0}) Call(f);
    cmd32::ReleaseCommand();
    EndList();
}
struct Ring {
    Ring *prev=this,*next=this;
    void Remove() { Call(0x794d40,{P(this)}); }
    void Add(Ring& to) { Remove();prev=to.prev;next=&to;prev->next=this;to.prev=this; }
    void Clear() { while (next!=this) Call(0x794d60,{P(next)}); }
};
struct Listener { U vt=0x13649d8;Ring link; };
struct Queue {
    Ring head;
    U unit;
    Vector values;
    U type,lastType,value;
    bool dirty,flag29;
    explicit Queue(U owner=0) {
        Check(Call(0x794c10,{},{P(this),owner})==P(this) && unit==owner);
        Check(head.prev==&head && head.next==&head && !values.Size());
        Check(!type && !lastType && !value && dirty && !flag29);
    }
    void Reset() {
        head.Clear();
        U out=0;
        Call(0x6c5e40,{0,0,0,0,0,P(&values)},{P(&out),values.begin,values.end});
    }
    ~Queue() { Call(0x794c80,{},{P(this)}); }
};
static_assert(sizeof(Queue)==44);
} // namespace cmdqueue32
