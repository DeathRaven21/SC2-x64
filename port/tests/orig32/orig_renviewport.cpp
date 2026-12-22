#include "renviewport.h"

namespace renview {
struct Original {
    U view=0,local[0xce8/4]{};
    Owner owners[12]{};
    void Create(bool factory,bool parent,const char* name,Size size,bool dual) {
        if (factory)
            view=Call(0xa04e40,{0,0,0,0,P(&size)},{U(parent),P(name),U(dual)});
        else {
            view=P(local);
            Check(Call(0x9ff320,{0,0,U(parent)},{view,P(name),P(&size),U(dual)})==view);
        }
        Check(view && Word(view)==0x1395f64 && Field(view,0xaf0)==0x139688c);
        Call(0xa04ec0,{view});
        Check(Call(0xa04e30)==view);
    }
    U Batch() { return Call(Word(Word(view)+0x21c),{0,view}); }
    void Describe() {
        Check(!Field(view,0x124) && !Field(view,0xc6c) && !Field(view,0xce0) && !Field(view,0xce4));
        Check(!Field(view,0xc74) && !Field(view,0xc78) && !Field(view,0xc7c));
        for (U p=0xc80;p<0xce0;p+=4) Check(!Field(view,p));
        for (U p=0xb08;p<=0xb14;p+=4) Check(!Field(view,p));
        renview::Describe(Flag(view,0x194),Field(view,0x198),Field(view,0x19c),
                          Field(view,0xaf4),Flag(view,0xaf8),Flag(view,0xaf9),Flag(view,0xafa),
                          Field(view,0xb04),bool(Batch()));
    }
    void Place(U k,U tag) {
        U target=view+(k<2?0xc5c+8*k:0xc90+8*(k-2));
        owners[k]={P(control),1,1,tag};
        Word(target)=tag;
        Word(target+4)=P(owners+k);
    }
    void Batches() {
        Call(0xa06030,{Allocate(1),0,0,0,0,view+0xc80});
        Call(0xa060a0,{Allocate(2),0,0,0,0,view+0xc88});
        Check(Batch() && Batch()==Field(view,0xc88));
        for (U i=0;i<2;++i) {
            U p=view+0xc80+8*i,block=Word(p+4);
            Check(Word(block)==(i?0x13961a4u:0x1396190u));
            Check(Word(block+4)==1 && Word(block+8)==1 && Word(block+12)==Word(p));
            Check(!Call(Word(Word(block)+12),{0,block},{0}));
        }
    }
    void ClearShadow() { Call(0xa0cf10,{0,0,0,0,view+0xaf0}); }
    void ClearBatches() {
        Call(0xa05900,{view+0xc88});
        Call(0xa05870,{view+0xc80});
        Check(!Batch());
    }
    void Destroy(U i) {
        Call(0xa04ec0,{0});
        if (i&4) Check(Call(0x9ff530,{0,view},{1})==view);
        else if (i&2) Check(Call(0x9ff530,{0,view},{0})==view);
        else Call(0x9ff5e0,{},{view});
        for (auto& o:owners) Check(!o.table);
        view=0;
    }
    void Owners(U i) {
        for (U k=0;k<2;++k) {
            U owner[2]{};
            U tag=k+1;
            Call(k?0xa060a0:0xa06030,{Allocate(tag),0,0,0,0,P(owner)});
            Check(owner[1] && Word(owner[1]+4)==1);
            U shared=owner[1];
            Word(shared+8)=2;
            Call(k?0x9ff5a0:0x9ff560,{P(owner)});
            Check(!Word(shared+4) && Word(shared+8)==1);
            Check(Call(Word(Word(shared)),{0,shared},{1})==shared);
            Call(k?0xa066b0:0xa06690,{0,0,0,0,Allocate(tag)});
        }
        U shadow[0x17c/4]{};
        Check(Call(0xa0c500,{P(shadow)})==P(shadow));
        if (i&1) Call(0xa0c550,{0,P(shadow)},{0});
        else Call(0xa0c570,{0,P(shadow)});
        Owner block{P(control),1,1,15};
        U target[]{15,P(&block)};
        Call(0xa05640,{P(target)});
        Check(!target[0] && !target[1] && !block.table);
    }
};
} // namespace renview
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    renview::Prepare();
    return renview::Cases<renview::Original>(argc,argv);
}
