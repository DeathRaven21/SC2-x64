#include "user_command.h"
#include "../usercommands_fixture.h"

namespace usercommands {
using bvser32::Word;
struct Original {
    const Sample& s;
    usercmd32::Database db{s.source};
    U view[0x418/4]{},units[4][0x1ac/4]{},observer[2]{};
    unitmap32::DB<4> entities;
    explicit Original(const Sample& data) : s(data) {
        for (U i=0;i<4;++i) {
            units[i][0x1a8/4]=i+12;
            entities.nodes[i].key=i+12;
            entities.nodes[i].value=P(units[i]);
        }
        Word(P(view)+0x60)=P(entities.head);
        Word(P(view)+0x64)=4;
        Word(P(view)+0x414)=db.Address();
        Word(0x18ca63c)=P(view);
    }
    ~Original() { Word(0x18ca63c)=0; }
    U Allocate() { return db.Allocate(); }
    void Create(U id,bool predicted,U beat,U formation) {
        U constant[15]{id,formation,0x3f800000};
        constant[14]=15;
        Call(0x405770,{0,P(constant+8)},{P("local command preview"),21});
        auto c=db.Create(P(constant),predicted,beat);
        U head=Word(db.Address()+0xcb8);
        U minimum=Call(0xa56a20,{Word(head+4)});
        Check(minimum==Word(head));
        Show(Word(minimum+12));
        Check(c && c==db.Find(id) && Word(c+0xe4)==21);
        Call(0x4034a0,{0,P(constant+8)});
    }
    void Bind(U id) {
        U c=db.Find(id);
        observer[0]=c;observer[1]=Word(c);Word(c)=P(observer);
        alignas(8) U variable[30]{};
        Call(0x6031f0,{P(variable)});
        U v=P(variable);
        Word(v+0x64)=s.number;
        Word(v+0x18)=2;
        Word(v+0x1c)=s.offset;
        Word(v+0x20)=14;
        float p[]{s.point[1],s.point[0],s.point[2]};
        std::memcpy(reinterpret_cast<void*>(v+0x24),p,12);
        U base=Word(v);
        for (U i=0;i<s.units;++i) Word(base+4*i)=13+i;
        Word(v+4)=base+4*s.units;
        Word(Word(v+0x48))=0x20004;
        Word(v+0x4c)+=4;
        Call(0xaa7610,{0,0,0,0,0,v},{c});
        Call(0x620880,{0,0,0,0,v});
    }
    void Edit(U id) {
        U c=db.Find(id);
        for (U index:{0,1,0}) Call(0xaa7030,{0,0,0,0,0,c},{s.beat,P(units[index])});
        Call(0xaa7200,{},{c,s.beat,U(s.add)});
        Call(0xaa7360,{},{c,s.beat,s.type});
        for (U index:{1,2}) Call(0xaa7150,{0,0,0,0,0,c},{s.beat+1,P(units[index])});
        Call(0xaa7270,{},{c,s.beat+1,U(s.subtract)});
        Call(0xaa7030,{0,0,0,0,0,c},{s.beat+2,P(units[3])});
        U target[6]{1,P(units[1]+2),units[1][2]};
        units[1][2]=P(target+1);
        Call(0xaa72e0,{},{c,s.beat+2,P(target)});
        Target(c);
        Call(0x659980,{0,P(target)});
        U cells[]{P(s.cells),P(s.cells+4),P(s.cells+4),P(s.cells)};
        Call(0xaa73d0,{},{c,s.beat+3,P(cells),P(s.point)});
    }
    void Target(U c) {
        U target[6]{};
        Check(Call(0xaa6780,{c},{P(target)})==P(target));
        Show(target[0]);
        if (target[0]==1) Show(Word(target[1]+0x1a0));
        if (target[0]==2) for (int i=3;i<6;++i) Show(target[i]);
        Call(0x659980,{0,P(target)});
    }
    void Read(U id) {
        U c=db.Find(id);
        Show(c!=0);
        if (!c) return;
        Show(Word(c+4));Show(Word(c+0xb4));
        Show(Word(c+0xed)&255);Show(Word(c+0xee)&255);
        Show(Call(0xaa69c0,{0,0,c}));Show(Call(0xaa6880,{0,0,0,0,0,c}));Target(c);
        U cells=Call(0xaa6920,{0,0,0,0,0,c});
        Show((Word(cells+4)-Word(cells))/4);
        if (Word(cells)!=Word(cells+4)) Show(Word(Word(cells))&0xffff);
        for (auto& unit:units) Show(Call(0xaa6b70,{},{c,P(unit)})&255);
        Check(Call(0xaa6cc0,{},{c})==c+0x28);
        Show(Word(c+0x30));
        U head=Word(c+0x2c);
        usercmd32::Visit(Word(head+4),head);
        U n=Word(c+0x24);
        Show(n);
        for (U i=0;i<n;++i) {
            U j=(Word(c+0x20)+i)%Word(c+0x1c);
            U edit=Word(Word(c+0x18)+4*j);
            Show(Word(edit));Show(Word(edit+4));Show(Word(edit+0x10));
            U first=Word(edit+0x30),last=Word(edit+0x34);
            Show((last-first)/4);
            while (first<last) { Show(Word(first));first+=4; }
        }
    }
    void Advance(U beat) { db.Advance(beat); }
    void Remove(U a,U b) { U ids[]{a,b};db.Remove(ids,2); }
    void CheckEmpty() { Check(!observer[0] && !observer[1] && !Word(db.Address()+0xcbc)); }
};
} // namespace usercommands

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return usercommands::Test<usercommands::Original>(argc,argv);
}
