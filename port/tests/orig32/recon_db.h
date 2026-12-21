#pragma once
#include "recon_key.h"

namespace recondb32 {
using namespace bvser32;
inline void Register() {
    reconkey32::Register();
    for (U f:{0x67f9e0,0x682100}) {
        U p=Call(f);
        blueprint32::Check(p==0x18d79cc && Word(p+12)==0x67f9a0 && Word(p+16)==0x67f9c0);
        Call(f==0x67f9e0 ? 0x67fa10:0x67fa40);
        blueprint32::Check(Word(p+4)==p+4 && Word(p+8)==p+4);
    }
    Call(0x106f380);
    Call(0xb661b0);
}
inline void Finish() {
    Call(0x10a6a90);
    reconkey32::Finish();
}
} // namespace recondb32
