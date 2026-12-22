#include "custom_ai_owners.h"
#include "../customainested_fixture.h"

namespace customainested {
struct Original {
    Option option;
    Tree map;
    explicit Original(U i) : option(i%2),map(i%2?
        Tree{option.Address()+0xcc,0,0xc42a30,0,0xc43b80,0xc43a10,0xc439f0}:
        Tree{option.Address()+0x9c,0,0xc405f0,0,0xc43ac0,0xc40790,0xc40770}) {}

    // There is no external insert caller for these nested maps. Use their
    // allocators and value constructors to make complete all-black trees.
    U Fill(U parent,U first,U last) {
        if (first==last) return map.End();
        U key=(first+last)/2;
        U p=Call(option.kind?0xc43460:0xc407d0);
        Field(p+4)=parent;Field(p+12)=key;
        U value=p+16;
        if (option.kind) {
            Check(Call(0xc31f00,{},{value})==value);
            StringCall(0xc32020,value,Item(key));
            StringCall(0xc321c0,value,Item(key));
            Call(0xc32320,{value},{key,Bits(key)});
        } else {
            Check(Call(0xc31dd0,{},{value})==value);
            Field(value)=Bits(key);
            Call(0xc31ea0,{value},{key,Bits(key)});
        }
        Field(p)=Fill(p,first,key);
        Field(p+8)=Fill(p,key+1,last);
        return p;
    }
    void Seed(U n) {
        U head=map.End(),root=Fill(head,1,n+1);
        Field(head+4)=root;
        Field(head)=Call(map.minimum,{root});
        Field(head+8)=Call(map.maximum,{root});
        Field(map.object+8)=n;
    }
    void Trace() const {
        U p=map.Begin();
        for (U i=0;i<map.Size();++i) {
            Check(p!=map.End());
            U key=Field(p+12),value=p+16;
            if (!option.kind) {
                Value(key,Field(value),CallSSE(0xc31ec0,{0,0,0,0,0,value},{key}));
            } else {
                Value(key,Call(0xc322d0,{},{value}),Call(0xc32340,{0,0,0,0,0,value},{key}));
                Text(Read(value+0x20));
            }
            p=map.Step(p,map.next);
        }
        Check(p==map.End());
    }
    void Copy() const {
        Original copy(*this);
        Check(copy.map.End()!=map.End());
        copy.Trace();
    }
    Original(const Original& other) : option(other.option),map(other.map) {
        map.object=option.Address()+0x9c;
    }
    void Erase(U a,U b) {
        U position=map.Erase(a,b);
        Word(position==map.End()?~0u:Field(position+12));
    }
};
void PairCleanup() {
    for (U fn:{0xc430c0,0xc44400,0xc44610,0xc43860}) {
        U row[11]{},p=P(row);
        Call(0xc31dd0,{},{p+16});
        Call(0xc31ea0,{p+16},{3,123});
        Call(fn,{},{fn==0xc43860?p+12:p});
        Check(!Field(p+32) && !Field(p+36));
    }
    for (U fn:{0xc44650,0xc446a0}) {
        U row[23]{},p=P(row);
        Call(0xc31f00,{},{p+16});
        StringCall(0xc32020,p+16,Item(3));
        Call(0xc32320,{p+16},{2,4});
        Call(fn,{},{fn==0xc446a0?p+12:p});
        Check(!Field(p+80) && !Field(p+84));
    }
}
} // namespace customainested

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    customaioptions::MapCleanup(0xc406b0,0xc40747,0xc42890);
    customaioptions::MapCleanup(0xc42920,0xc4299a);
    customainested::PairCleanup();
    return customainested::Run<customainested::Original>(argc,argv);
}