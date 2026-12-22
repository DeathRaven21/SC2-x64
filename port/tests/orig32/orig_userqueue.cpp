#include "user_queue.h"
#include "../userqueue_fixture.h"

namespace userqueue {
using bvser32::Word;
struct Original {
    U unit[0x1ac/4]{},view[0x418/4]{};
    usercmd32::Database db{0};
    usercmd32::Queue queue{P(unit)};
    Original() {
        unit[0x1a8/4]=24;
        view[0x414/4]=db.Address();
        Word(0x18ca63c)=P(view);
        for (U i=0;i<8;++i) {
            U constant[15]{i};
            constant[14]=15;
            db.Create(P(constant),false,0);
        }
    }
    ~Original() { Word(0x18ca63c)=0; }
    void Apply(U* ids,U n) { queue.Apply(ids,n); }
    void Advance(U beat) { queue.Advance(beat); }
    void Add(U id,U beat,U reference) { queue.Add(db.Find(id),beat,reference); }
    void Remove(U id,U beat) { queue.Remove(db.Find(id),beat); }
    void Clear(U beat) { queue.Clear(beat); }
    void Write(U p) { Show(p?Word(p+0xb0):~0u); }
    void Read() {
        U n=Call(0xa1db00,{queue.Address()});
        U first=Call(0xa1db20,{queue.Address()}),end=Call(0xa1db30,{queue.Address()});
        Check(first==Word(queue.Commands()) && end==Word(queue.Commands()+4) && n==(end-first)/8);
        Show(n);
        for (U link=first;link<end;link+=8) Write(Word(link));
        Write(n ? Call(0xa1db40,{queue.Address()}):0);
        Write(queue.First());Write(queue.Last());
        for (U k=0;k<8;++k) {
            U c=db.Find(k);
            Show(queue.Contains(c));
            Show(Call(0xaa6b70,{},{c,P(unit)})&255);
        }
    }
};
} // namespace userqueue

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return userqueue::Run<userqueue::Original>(argc,argv);
}
