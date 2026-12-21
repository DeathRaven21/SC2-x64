#pragma once
#include "ai_brain_lua.h"

namespace armyresearch32 {
using namespace blueprint32;

// Invoke just the contiguous ResearchDefinitions block of the CArmyImpl
// constructor with its local frame. The end hook returns before any other
// army services run. Only the in-memory test image is changed.
static __attribute__((naked)) void EndLoad() { asm volatile("ret"); }
[[maybe_unused]] static __attribute__((naked)) void Load(U) {
    asm volatile("pushl %ebp\n\tpushl %edi\n\tpushl %esi\n\tpushl %ebx\n\t"
                 "movl 20(%esp),%ebp\n\txorl %edi,%edi\n\tsubl $0x2ac,%esp\n\t"
                 "movl $0x80d0a5,%eax\n\tcall *%eax\n\t"
                 "leal 0x15c(%esp),%ecx\n\tmovl $0x41f710,%eax\n\tcall *%eax\n\t"
                 "addl $0x2ac,%esp\n\tpopl %ebx\n\tpopl %esi\n\tpopl %edi\n\tpopl %ebp\n\tret");
}
inline void Prepare() {
    aibrain32::Setup();
    HookJump(0x80d7fa,reinterpret_cast<void*>(EndLoad));
}

inline void InitMap(U map,bool definitions) {
    U head=Word(map+4)=Call(definitions?0x817010:0x816360);
    Check(head!=0);
    *reinterpret_cast<unsigned char*>(head+(definitions?0x41:0x19))=1;
    Word(head)=Word(head+4)=Word(head+8)=head;
    Word(map+8)=0;
}

inline void ClearMap(U map,bool definitions) {
    U head=Word(map+4),result=0;
    Call(definitions?0x815530:0x81d710,{0,0,0,0,map,P(&result)},{Word(head),head});
    Check(!Word(map+8) && Word(head)==head && result==head);
}
inline void ReleaseMap(U map,bool definitions) {
    ClearMap(map,definitions);
    Call(0xbbc8a0,{},{Word(map+4)});
}
template<class F> void Walk(U head,U node,const F& visit) {
    if (node==head) return;
    Walk(head,Word(node),visit);
    visit(Word(node+12),node+16);
    Walk(head,Word(node+8),visit);
}
template<class F> void Walk(U map,const F& visit) {
    U head=Word(map+4);
    Walk(head,Word(head+4),visit);
}

struct Data {
    U army,definitions,changes;
    explicit Data(U owner) : army(owner),definitions(owner+0x280),changes(owner+0x28c) {
        InitMap(definitions,true);
        InitMap(changes,false);
    }
    Data(const Data&)=delete;
    ~Data() { ReleaseMap(changes,false);ReleaseMap(definitions,true); }
    U Count() const { return Word(definitions+8); }
    U Find(U id) const { return Call(0x810000,{0,army},{id}); }
    void Update(U id,U mask,bool enable,U value) {
        Call(0x810160,{0,army},{id,mask,U(enable),value});
    }
};
} // namespace armyresearch32
