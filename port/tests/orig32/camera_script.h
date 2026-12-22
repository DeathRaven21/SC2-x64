#pragma once
#include "script_task.h"
#include "../camref_fixture.h"

namespace camerascript32 {
using camref::Check;
using namespace bvser32;
inline void Setup() {
    scripttask32::Setup();
    Call(0x1087e60);
    Call(0x1087e80);
    U type=Lookup(0x156d120);
    Check(type==0x18ecdd0);
    if (!Word(type+8)) Call(0x9c15e0,{0,type});
    Check(Word(type+8)==0x10f0 && Call(0x9b9b50)==type);
    U descriptor[0x78/4]{};
    Call(0xb5cb00,{0,P(descriptor)});
    descriptor[0]=Word(type);
    Check(Call(0x9c1610,{0,P(descriptor)},{0})==P(descriptor));
}
inline void Finish() {
    Call(0x10ba4b0);
    scripttask32::Finish();
}

// Construct only the script-event base, name and camera list. Other fields
// are installed by each fixture before it exercises specific camera methods.
struct Camera {
    script32::State state;
    alignas(16) U raw[0x10f0/4]{},vtable[64]{};
    U c=P(raw),event=c+12,object=c+28;
    U registry=Call(0x9c12a0),previous[3]{},slots[1]{c};
    explicit Camera(const char* name) {
        std::memcpy(previous,reinterpret_cast<void*>(registry+4),sizeof previous);
        Word(registry+4)=P(slots);
        Word(registry+8)=Word(registry+12)=P(slots+1);
        Word(c)=P(vtable);
        vtable[1]=0x9b9bb0;
        Check(Call(0x4fd5e0,{},{event})==event);
        Word(object)=0x1393f10;
        Word(c+0x5e0)=15;
        Call(0x405770,{0,c+0x5c8},{P(name),U(std::strlen(name))});
        Check(!state.Run("current={}"));
        scripttask32::Attach(state,object,"current");
        Call(Slot(0x18ecdac,0),{0,0x18ecdac},{P(state.wrapper)});
        Check(!state.Top());
    }
    void Remove() { Word(registry+8)=Word(registry+4); }
    ~Camera() {
        std::memcpy(reinterpret_cast<void*>(registry+4),previous,sizeof previous);
        Word(object)=0x1348a68;
        Call(0x4fd680,{},{event});
        Call(0x4034a0,{0,c+0x5c8});
    }
};
} // namespace camerascript32
