#include "simbeat_original.h"
#include "../skirmqueue_fixture.h"

namespace skirmqueue {
struct Original : simbeat::Original {
    U state[0xb0/4]{},tokens[count][2]{},queue=P(state)+0x94,watch=P(state)+0x88;
    static U __thiscall Brain(U) { static U emptyBrain[0xd4/4]{};return P(emptyBrain); }
    explicit Original(const Trial& v) : simbeat::Original(v) {
        state[2]=sim;
        Word(sim+0x8f8)=P(state);
        armyVT[7]=P(reinterpret_cast<void*>(Brain));
        Call(0x93f9f0,{queue});
    }
    void Request(U j) { Show(Call(0x93e8c0,{},{P(state),P(tokens[j])})&255); }
    void Expire(U j) {
        auto& head=tokens[j][1];
        while (head) {
            U p=head;
            head=Word(p+4);
            Word(p)=Word(p+4)=0;
        }
    }
    void Active(bool active) { state[3]=active; }
    void Direct() { Call(0x93e3f0,{P(state)}); }
    U Id(U slot) {
        U address=Call(0x93f9e0,{slot});
        if (!address) return 0;
        for (U j=0;j<count;++j) if (address==P(tokens[j])) return j+1;
        std::abort();
    }
    void TraceQueue() {
        std::putchar('/');
        Show(Word(sim+0x920));Show(state[0x3c/4]);Show(Id(watch));
        Show(state[0x90/4]);Show(state[0xa4/4]);
        U first=0,last=0;
        Call(0x93fa40,{P(&first),queue});
        Call(0x93fa50,{P(&last),queue});
        Check((Call(0x93fa60,{0,queue})&255)==(first==last));
        Show((last-first)/8);Show((Word(queue+12)-first)/8);
        U it=first,index=0;
        while (Call(0x93fb70,{P(&it),0,P(&last)})&255) {
            U slot=Call(0x93fa70,{queue,0,index++});
            Check(Call(0x93fb40,{P(&it)})==slot);
            Check(Call(0x93fb50,{P(&it)})==slot);
            Show(Id(slot));
            U before=0;
            Call(0x93fb60,{P(&before),0,P(&it)});
            Check(before==slot && it==slot+8);
        }
        for (auto& token:tokens) {
            for (U p=token[1];p;p=Word(p+4))
                Show(p==watch ? 0x88:1+(p-first)/8);
            Show(0);
        }
    }
    void Finish() {
        Call(0x93fa00,{0,0,0,0,queue});
        Call(0x93f930,{0,watch});
        for (auto& token:tokens) Check(!token[1]);
    }
};
} // namespace skirmqueue

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    simbeat::Redirect(false,true);
    return skirmqueue::Cases<skirmqueue::Original>(argc,argv);
}
