#include "maui_control.h"
#include "vector_length.h"
#include "../mauidraworder_fixture.h"

namespace mauitest {
using namespace maui32;
static void __thiscall DrawItem(U self,U,U pass) { Draw(Word(self+0x140),pass); }
static void __thiscall PauseItem(U self,U flag) {
    Pause(Word(self+0x140),bool(flag&255));
    Call(0x9840d0,{0,self},{flag});
}
struct Original : State {
    U nodes[controls][0x144/4]{},table[29]{};
    U At(U i) { return P(nodes[i]); }
    Original() {
        for (U i=0;i<controls;++i) {
            Run("c={}");
            U c=At(i);
            Construct(c,"c",i?At(Parent(i)):0);
            if (!i) {
                Root(c);
                std::memcpy(table,reinterpret_cast<void*>(Word(c)-4),sizeof(table));
                table[7]=P(reinterpret_cast<void*>(&DrawItem));
                table[27]=P(reinterpret_cast<void*>(&PauseItem));
            }
            Word(c)=P(table+1);
            Word(c+0x140)=i;
        }
    }
    ~Original() {
        for (U i=controls;i-->0;) {
            U c=At(i);
            Call(0x987f50,{c+0x34});
            Check(Word(c+0x34)==c+0x34 && Word(c+0x38)==c+0x34);
            Delete(c);
        }
    }
    void Set(U i,float depth,float alpha,U pass,bool hidden,bool dead) {
        U c=At(i);
        Call(0x9804e0,{},{c+0xc0,Bits(depth)});
        Word(c+0xf0)=Bits(alpha);
        Word(c+0xfc)=pass;
        Byte(c+0xea)=hidden;
        Byte(c+0xec)=dead;
    }
    void Build(bool dirty,U pass) {
        U c=At(0);
        Byte(c+0xe8)=dirty;
        Call(0x983e70,{},{c});
        U first=Word(c+0xdc),end=Word(c+0xe0),cap=Word(c+0xe4);
        std::printf(" /%u.%d",(cap-first)/4,Byte(c+0xe8));
        for (U p=first;p<end;p+=4) Item(Word(Word(p)+0x140));
        for (U i=0;i<controls;++i) std::printf(" %08x",Word(At(i)+0xd4));
        if (first==end) return;
        U slot=first+4*(pass%((end-first)/4)),saved=Word(slot);
        Word(slot)=0;
        Call(0x983fc0,{0,0,0,0,0,c},{0,pass});
        Word(slot)=saved;
    }
    void PauseTree(bool paused) { Call(0x9840d0,{0,At(0)},{U(paused)}); }
    void Standalone(U count,U available,U seed) {
        U order[4]{};
        for (U i=0;i<count;++i) {
            U value=At(Next(seed)%controls);
            auto pos=(i%4)?i:Next(seed)%(i+1);
            Call(0x988410,{P(&value)},{P(order),order[1]+pos*4});
        }
        Check(order[2]==order[1]+count*4);
        if (available==~0u) Call(0x9894d0,{},{order[1],order[2],0});
        else {
            U scratch=available?Call(0xefe00e,{},{available*4}):0;
            U temp[5]{scratch,scratch,scratch,available,P(temp)};
            // A two-item merge with an empty right run still reads its
            // middle iterator. Pad the outer boundary with a no-swap guard.
            U slots[602]{},end[0x130/4]{};
            Check(count<602);
            if (count) std::memcpy(slots,reinterpret_cast<void*>(order[1]),count*4);
            Word(P(end)+0xd4)=0x7f800000;
            slots[count]=P(end);
            Call(0x989d20,{},{P(slots),P(slots+count),count,P(temp),0});
            Check(slots[count]==P(end));
            if (count) std::memcpy(reinterpret_cast<void*>(order[1]),slots,count*4);
            Check(temp[2]<=scratch+4*available);
            Call(0x989ce0,{P(temp)});
        }
        std::printf(" /%u",(order[3]-order[1])/4);
        for (U p=order[1];p<order[2];p+=4) Item(Word(Word(p)+0x140));
        Call(0x988040,{0,0,0,0,P(order)});
        Check(!order[1] && !order[2] && !order[3]);
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::Prepare();
    Call(0xb661b0);
    int status=mauitest::Cases<mauitest::Original>(argc,argv);
    maui32::Finish();
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0x9885d0);
    mauitest::Check(vector32::captured);
    return status;
}
