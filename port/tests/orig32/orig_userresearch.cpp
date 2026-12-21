#include "user_research.h"
#include "../userresearch_fixture.h"

namespace userresearch {
using bvser32::Word;
struct Original {
    struct Manager {
        U* vt;
        U slots[18]{};
        Manager() : vt(slots) { slots[17]=P(reinterpret_cast<void*>(&Emit)); }
        static void __thiscall Emit(Manager*,U* message) {
            Wire(reinterpret_cast<const char*>(message[0]),message[1]-message[0]);
        }
    } manager;
    U send[2]{};
    local32::Driver driver{P(send),1};
    researchui32::Army armies[2];
    researchui32::Database db;
    researchui32::View view{db,driver,armies};
    explicit Original(U source):db(source) { Call(0x7f0970,{P(send),P(&manager)}); }
    void Apply(U* ids,U n) { armies[0].Apply(ids,n); }
    void Create(U id,U value,bool pending,U beat) { db.Create(id,value,pending,beat); }
    void Confirm(U id,U index,U type,U value) {
        U c=db.Find(id),data[]{index,type,value};
        Call(0xacfae0,{P(data),c});
        Call(0xacf7f0,{c});
    }
    void Erase(U* ids,U n) { db.Erase(ids,n); }
    U Allocate() { return db.Allocate(); }
    void Add(U id,U beat,U which) { armies[which].Add(db.Find(id),beat); }
    void Clear(U beat) { armies[0].Clear(beat); }
    void Remove(U id,U beat) { armies[0].Remove(db.Find(id),beat); }
    void Advance(U beat) {
        for (auto& army:armies) army.Advance(beat);
        db.Advance(beat);
    }
    void Submit(U army,U beat,U tech,U position,bool clear) {
        driver.Set(beat,0,1);
        view.Focus(army);
        Call(0xaa1930,{},{~0u,~0u,tech,position,1,clear});
    }
    U Id(U c) { return c?Word(c+4):~0u; }
    U Last(U army) { return Id(armies[army].Last()); }
    void Read(U id,U which=0) {
        auto& q=armies[which];
        U v=q.Commands();
        Show((Word(v+4)-Word(v))/8);
        for (U i=Word(v);i<Word(v+4);i+=8) Show(Id(Word(i)));
        Show(Id(q.First()));Show(Last(which));
        U c=db.Find(id);
        Show(c!=0);
        if (!c) return;
        Show(q.Contains(c));
        Show(Word(c+8));Show(Word(c+12));
        Show(Word(c+16));Show(Call(0xacf740,{0,0,0,0,0,c}));Show(Call(0xacf7e0,{c}));
        Show(Word(c+28)&255);Show(Word(c+32));Show(Word(c+64));
        if (Word(c+64)) {
            U e=Call(0xacfd20,{0,0,c+0x24});
            Show(Word(e));Show(Word(e+4));Show(Word(e+16));
        }
    }
};
} // namespace userresearch

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    clients::Init();
    return userresearch::Run<userresearch::Original>(argc,argv);
}
