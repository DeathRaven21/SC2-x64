#pragma once
#include "bvser.h"
#include <cstdlib>
#include <cstring>

namespace entitycatch32 {
using bvser32::Word;
using U=std::uint32_t;
// The fixture cannot unwind a Microsoft C++ exception across the host. Run
// the catch bodies against a local frame and the real what() vtable.
static __attribute__((naked)) U InvokeCatch(U,U) {
    asm volatile("pushl %ebp\n\tmovl 12(%esp),%ebp\n\tcall *8(%esp)\n\tpopl %ebp\n\tret");
}
inline void CheckHandler(U info,U handler,U continuation,int offset=-20,U highState=3) {
    auto Require=[](bool ok) { if (!ok) std::abort(); };
    U block=Word(info+16),entry=Word(block+16);
    Require(Word(info)==0x19930522 && Word(info+12)==1);
    Require(Word(block)==1 && Word(block+4)==highState && Word(block+12)==1);
    U descriptor=Word(entry+4);
    Require(Word(entry)==8 && descriptor==0x151cc68 && Word(entry+8)==U(offset));
    Require(Word(entry+12)==handler);
    Require(Word(0x1441884+12)==0x1441894 && Word(0x1441894)==3);
    Require(Word(Word(0x1441894+8)+4)==descriptor);
    U error[10]{0x131f1cc},frame[7]{P(error)};
    Require(offset==-20 || offset==-24);
    std::strcpy(reinterpret_cast<char*>(error+4),"failure");
    error[9]=15;
    Require(Word(error[0]+4)==0x405930);
    Require(InvokeCatch(handler,P(frame-offset/4))==continuation);
}
} // namespace entitycatch32
