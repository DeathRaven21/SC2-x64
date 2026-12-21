#pragma once
#include "world_view.h"
#include "../worldinput_fixture.h"

namespace worldselect {
struct Input : Original {
    script32::State ui;
    U* widget=controller+0x28/4;
    U ownerData[16]{},vt[6]{},a[2]{P(vt),0},x[2]{P(vt),1},r[2]{P(vt),2};
    static auto& Byte(U addr) { return *reinterpret_cast<std::uint8_t*>(addr); }
    static void __thiscall Start(U* timer,U delay,U once) {
        Show(0xa0+timer[1]);Show(delay);Show(once);
    }
    static void __thiscall Stop(U* timer) { Show(0xb0+timer[1]); }
    static U __cdecl Key(U) { return 0; }
    Input(Data& grids,U rules) : Original(grids,rules) {
        ownerData[0x30/4]=P(ui.wrapper);
        Word(0x18ca5d0)=P(ownerData);Word(0x18f3b28)=P(controller);
        Byte(0x18f3b25)=1;Byte(0x18cad42)=1;
        view.data[0x28/4]=P(ui.wrapper);
        view.data[0x50c/4]=1;view.data[0x524/4]=~0u;
        VerifyInput(!ui.Run(inputScript));
        blueprint32::Get(P(ui.wrapper),widget+8,"world");
        vt[4]=P(reinterpret_cast<void*>(Start));vt[5]=P(reinterpret_cast<void*>(Stop));
        widget[0x87c/4]=P(a);widget[0x880/4]=P(x);widget[0x848/4]=P(r);
        Call(0x9c5d40,{0,0,0,0,P(formation)});
        Call(0x9c5d40,{0,0,0,0,view.Address()+0x4e4});
        formation[0x38/4]=~0u;formation[0x58/4]=0x3f000000;
    }
    ~Input() {
        Byte(0x18f5634)=0;Byte(0x18ca540)=0;
        Call(0x9c2560,{P(formation)});
        Call(0x9c2560,{view.Address()+0x4e4});
        blueprint32::Release(widget+8);
        Word(0x18ca5d0)=Word(0x18f3b28)=0;
    }
    U Send(U type,U key,U mods,U button=14) {
        U event[15]{type};
        event[6]=key;event[8]=mods;event[9]=P(widget);event[14]=button;
        return Call(0xc223f0,{0,P(widget)},{P(event)})&255;
    }
    void ShowQueues() {
        for (auto& v:q) {
            U cmds=v.Commands();
            Show((Word(cmds+4)-Word(cmds))/8);
            for (U j=Word(cmds);j<Word(cmds+4);j+=8) Show(Word(Word(j)+0xb0));
        }
        VerifyInput(!ui.Top());
        std::printf("%s",blueprint32::Result(ui).c_str());
    }
};
} // namespace worldselect
