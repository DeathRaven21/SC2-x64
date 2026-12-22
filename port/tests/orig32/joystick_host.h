#pragma once
#include "bvser.h"
#include "../joymapper_fixture.h"

namespace joystick32 {
using joymapper::U;
using joymapper::State;
using joymapper::Check;
using bvser32::Word;

struct Pad {
    U vtable;
    State current,previous;
    U settings[3];
};
static_assert(sizeof(Pad)==0x60);
struct Device {
    U table[5]{},object=P(table);
    U context[6]{},slots[4]{},methods[3]{};
    Pad pads[4]{};
    U changed=0,polls=0,refreshes=0;
    static inline Device* active=nullptr;

    static U __thiscall Context(void*) { return P(active->context); }
    static U __thiscall Poll(void*) { ++active->polls;return active->changed; }
    static void __thiscall Refresh(void*) { ++active->refreshes; }
    static U __thiscall Read(Pad* pad) {
        auto id=U(pad-active->pads);
        std::printf("read %u ",id);
        return (active->changed>>id)&1;
    }
    static void __thiscall Write(Pad* pad) {
        std::printf("write %u ",U(pad-active->pads));
        joymapper::Print(pad->current);
        pad->current.vibrationPending=false;
    }
    void Count(unsigned n) {
        context[3]=P(slots);
        context[4]=P(slots+n);
        context[5]=P(slots+4);
    }
    Device() {
        active=this;
        table[1]=P(reinterpret_cast<void*>(Context));
        table[3]=P(reinterpret_cast<void*>(Poll));
        table[4]=P(reinterpret_cast<void*>(Refresh));
        methods[1]=P(reinterpret_cast<void*>(Read));
        methods[2]=P(reinterpret_cast<void*>(Write));
        for (U i=0;i<4;++i) {
            slots[i]=P(pads+i);
            pads[i].vtable=P(methods);
        }
        Count(4);
        Word(0x18f3234)=P(&object);
    }
    ~Device() {
        Word(0x18f3234)=0;
        active=nullptr;
    }
};
} // namespace joystick32
