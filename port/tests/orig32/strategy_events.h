#pragma once
#include "condition_task_archive.h"
#include "strategy_event_links.h"

namespace strategy32::triggers {
using namespace events;
inline U manager,spec;
inline void Register() {
    events::Register();
    VerifyHelper(0x18e93c4,0x934bf0,0x93aea0,0x934b60,0x937010,0x934b90,0x934bc0);
    VerifyHelper(0x18e93d8,0x934c80,0x934c90,0x934ca0,0x937070,0x934cd0,0x934d00);
    VerifyHelper(0x18e93ec,0x935480,0x93af20,0x9353f0,0x937120,0x935420,0x935450);
    VerifyHelper(0x18e9464,0x935510,0x935520,0x935530,0x937180,0x935560,0x935590);
    VerifyHelper(0x18e94dc,0x9365f0,0x93b020,0x936560,0x9373c0,0x936590,0x9365c0);
    VerifyHelper(0x18e94f0,0x936680,0x936690,0x9366a0,0x937420,0x9366d0,0x936700);
    for (U f:{0x10842a0,0x10842c0,0x1084300,0x1084320,0x1067a50,0x1067a70,0x1067c90,0x1067cb0,
              0x10695e0,0x1069600,0x1069640,0x1069660,0x1069690,0x1084620,0x1084660,0x10846c0,
              0x1084700,0x1084740,0x1084760,0x10847a0,0xb661b0}) Call(f);
    manager=Lookup(0x156586c);
    spec=Lookup(0x1538a34);
    Require(manager && spec && Call(0x934600)==event && Call(0x934660)==response && Call(0x9346c0)==manager);
}
inline void Finish() {
    for (U f:{0x10b7460,0x10b7430,0x10b73d0,0x10b73a0,0x10b7370,0x10b72e0,0x10b72b0,
              0x10a0140,0x10a0110,0x10a00b0,0x10a0080,0x10a0020,0x109d190,0x109d180,
              0x109d010,0x109d000,0x10b7060,0x10b7050,0x10b7020,0x10b7010}) Call(f);
    events::Finish();
}
inline U Create(U f,U t) {
    U out[5]{};
    Call(f,{0,0,0,0,P(out)},{0,0,0,P(out)});
    Require(out[0] && out[1]==t && out[4]==1);
    return out[0];
}
inline U At(U p,U n) { return Word(Word(p+4)+4*n); }
inline U Size(U p) { return (Word(p+8)-Word(p+4))/4; }
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
inline void Destroy(U p) {
    for (U j=0;j<Size(p+0x30);++j) {
        U r=At(p+0x30,j);
        for (U k=0;k<Size(r+0x14);++k) Call(0x93aea0,{},{At(r+0x14,k)});
        Call(0x93af20,{},{r});
    }
    Call(0x93b020,{},{p});
}
} // namespace strategy32::triggers
