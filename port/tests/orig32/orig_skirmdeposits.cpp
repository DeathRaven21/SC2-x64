#include "ai_brain_lua.h"
#include "ai_marker.h"
#include "spatial_entities.h"
#include "unit_runtime.h"
#include "../skirmdeposits_fixture.h"

namespace skirmdeposits {
using namespace aibrain32;
struct Node {
    Node *left=this,*parent=this,*right=this;
    stats32::Text name{};
    U value=0;
    unsigned char color=1,nil=1;
};
struct Original {
    static inline Original* current;
    Sim sim;
    marker32::Utility utility{P(&sim)};
    spatial32::Space space{64,64};
    U brain[0xf8/4]{},strategy[0xfc/4]{},base[0xc4/4]{},initial[0xc4/4]{};
    Node head,root;
    U armies[4][0x200/4]{},allies=2;
    unsigned char cells[4096]{};
    U grid[4]{64|(64u<<16),0,0,P(cells)},ptr=P(grid),holder=P(&ptr);
    U catalog[4]{0,P(&holder),P(&holder)+4,P(&holder)+4},owner=P(catalog);
    U resources[4]{0,P(Deposits),P(Deposits+12),P(Deposits+12)};
    U vtable[4]{},service=P(vtable);
    unit32::Unit units[N];
    U bp[N][0x60/4]{};
    category32::Category category{};
    static U __thiscall Get(void*) { return P(current->resources); }
    static U __thiscall Lookup(void*,const char* key) {
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return P(&current->category);
    }
    explicit Original(Trial d) {
        current=this;
        Word(0x18ca52c)=P(&sim);
        Check(Call(0x91d580,{},{P(base)})==P(base));
        auto pos=d.Position(),init=d.Initial();
        std::memcpy(base+0xa0/4,&pos,12);
        std::memcpy(initial+0xa0/4,&init,12);
        base[0xac/4]=Bits(d.Radius());
        initial[0xac/4]=Bits(d.InitialRadius());
        if (d.HasInitial()) {
            head.left=head.right=head.parent=&root;
            root.left=root.right=root.parent=&head;
            root.nil=0;root.value=P(initial);
            root.name.size=7;root.name.capacity=15;
            std::memcpy(root.name.small,"INITIAL",8);
        }
        for (U j=0;j<4;++j) armies[j][2]=j==3 ? 0:j;
        armies[0][(0xe0+32+8)/4]=P(&allies);
        armies[0][(0xe0+32+12)/4]=P(&allies)+4;
        strategy[0x58/4]=P(&head);strategy[0x5c/4]=d.HasInitial();
        strategy[0x4c/4]=base[0x34/4]=P(brain);
        brain[0x34/4]=P(armies[0]);brain[0xcc/4]=P(&sim);brain[0xd4/4]=P(strategy);
        if (!d.HasGrid()) holder=0;
        sim.data[0x92c/4]=P(&owner);
        sim.data[0x928/4]=P(&space);
        sim.data[0x8d4/4]=P(&service);
        sim.data[0x8f4/4]=utility.obj;
        sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        vtable[3]=P(reinterpret_cast<void*>(Get));
        category.Init();
        category.helper=P(&sim.rules);
        category.Add(33);
    }
    void Marker(U k,Point p) { utility.Put(k,p.x,p.y,p.z,"spot"); }
    void Add(U j,Point p,U army,bool dead,bool match) {
        auto& u=units[j];
        auto& name=*reinterpret_cast<stats32::Text*>(bp[j]+2);
        name.capacity=15;name.size=1;name.small[0]=char('a'+j);
        bp[j][0x5c/4]=match ? 33:34;
        Word(u.Obj()+0x19c)=P(bp[j]);
        Word(u.Obj()+0x198)=100+j;
        Word(u.Obj()+0x1b0)=P(armies[army]);
        Word(u.Obj()+0x18c)=dead ? 256:0;
        Point box[]{{p.x-1,p.y-1,p.z-1},{p.x+1,p.y+1,p.z+1}};
        space.Add(u.Entity(),j==9 ? 0x200:0x100);
        space.Update(u.Entity(),&p,box);
    }
    ~Original() {
        for (auto& u:units) space.Remove(u.Entity());
        Call(0x91d620,{},{P(base)});
        category.Reset();
        Word(0x18ca52c)=0;
        current=nullptr;
    }
    void Scan() { Call(0x91d770,{},{P(base)}); }
    void Refresh() { Call(0x91dbe0,{0,0,0,0,0,P(base)}); }
    void Change() {
        for (U j=0;j<N;++j) Word(units[j].Obj()+0x1b0)=P(armies[j%2]);
    }
    void Dump() {
        Value(base[0x90/4]);Value(base[0x94/4]);
        for (U p=base[0x84/4];p!=base[0x88/4];p+=20)
            for (U k=0;k<5;++k) Value(Word(p+4*k));
        std::puts("");
        for (auto& u:units) {
            Value(Word(u.Obj()+0x880)==P(base));
            Value(Call(0x91f290,{0,u.Obj(),0,0,0,P(base)}));
        }
    }
};
} // namespace skirmdeposits

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    spatial32::Prepare();
    for (auto* name:{"a","an extractor blueprint with a long name"}) {
        stats32::Text text{};
        stats32::Init(text,name);
        Call(0x91db00,{0,0,0,0,P(&text)});
        blueprint32::Check(!text.size && !text.small[0] && text.capacity==15);
    }
    return skirmdeposits::Cases<skirmdeposits::Original>(argc,argv);
}
