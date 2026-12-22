#include "orig32.h"
#include <initializer_list>
#include "../userintel_fixture.h"

namespace userintel {
struct Original {
    U view[0x460/4]{},actors[8][0x1c0/4]{};
    static U Word(U p) { return *reinterpret_cast<U*>(p); }
    Original() {
        Call(0xa8f910,{0,0,0,0,P(view)+0x5c});
        for (U offset:{0x448u,0x454u})
            Call(0x9c5d40,{0,0,0,0,P(view)+offset});
        for (U i=0;i<8;++i) actors[i][0x1a8/4]=ids[i];
    }
    ~Original() {
        for (U offset:{0x454u,0x448u}) Call(0x9c69a0,{P(view)+offset});
        for (auto& data:actors) Check(!data[2]);
        Call(0xa8f940,{P(view)+0x5c});
    }
    void Show(U i) { Call(0xa89a70,{P(actors[i])},{P(view)}); }
    void Hide(U i) { Call(0xa89aa0,{P(actors[i]),0,P(view)}); }
    void Kill(U i) { Call(0xa89ae0,{P(actors[i])},{P(view)}); }
    void Track(U i) { Call(0xa89b40,{P(actors[i]),P(view)}); }
    void Untrack(U i) { Call(0xa89b60,{P(actors[i])},{P(view)}); }
    U Find(U id) {
        U p=Call(0xa89bb0,{0,0,0,0,P(view)},{id});
        return p ? 1+Slot(p) : 0;
    }
    U Hidden(U i) { return (actors[i][0x1b8/4]>>8)&255; }
    U Links(U i) {
        U n=0;
        for (U p=actors[i][2];p;p=Word(p+4))
            Check(Word(p)==P(actors[i])+8 && ++n<=2);
        return n;
    }
    U Slot(U entity) {
        U slot=(entity-P(actors))/sizeof(actors[0]);
        Check(slot<8 && P(actors[slot])==entity);
        return slot;
    }
    U Members(U offset) {
        U owner=P(view)+offset,head=Word(owner+4),it[]{owner,Word(head)},mask=0,n=0;
        while (it[1]!=head) {
            U actor=Word(it[1]+12);
            Check(Word(it[1]+16)==actor+8 && ++n<=8);
            mask|=1u<<Slot(actor);
            Call(0x9c63a0,{},{P(it)});
        }
        Check(n==Word(owner+8));
        return mask;
    }
    U Killed() { return Members(0x448); }
    U Intel() { return Members(0x454); }
};
} // namespace userintel
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return userintel::Run<userintel::Original>(argc,argv);
}
