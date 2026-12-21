#include "ai_brain_lua.h"
#include "entity_set.h"
#include "spatial_entities.h"
#include "../aiarea_fixture.h"
#include <algorithm>

namespace aiarea {
using namespace aibrain32;
struct Node {
    Node *left,*parent,*right;
    U weak[2],key,blip;
    unsigned char color=1,nil=0;
};
static_assert(sizeof(Node)==32);
struct Recon {
    U vt=0x136722c,proxy=0;
    Node* head=&end;
    U size=0;
    Node nodes[count]{},end{};
    U tokens[count]{};
    Node* sorted[count]{};
    Node* Make(U first,U last,Node* parent) {
        if (first==last) return head;
        U mid=(first+last)/2;
        Node* n=sorted[mid];
        n->parent=parent;
        n->left=Make(first,mid,n);
        n->right=Make(mid+1,last,n);
        return n;
    }
    Recon() {
        for (U j=0;j<count;++j) if (j%7!=6) {
            nodes[j].key=Id(j);
            sorted[size++]=nodes+j;
        }
        std::sort(sorted,sorted+size,[](Node* a,Node* b){return a->key<b->key;});
        end.nil=1;
        end.left=sorted[0];
        end.right=sorted[size-1];
        end.parent=Make(0,size,head);
    }
};

struct Original {
    script32::State vm;
    Sim sim;
    Brain self;
    spatial32::Space space{64,64};
    Recon recon;
    U army[armyCount][0x278/4]{};
    U words[3][4]{};
    unit32::Unit units[count];
    U shapes[count][19]{};
    unit32::Entity plain;
    Blueprint bp[4]{};
    category32::Category all{};
    Original() {
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        self.At(0x34)=P(army[0]);
        self.At(0xcc)=P(&sim);
        sim.data[0x928/4]=P(&space);
        for (U j=0;j<armyCount;++j) {
            army[j][0]=0x137c9bc;
            army[j][2]=armyIndex[j];
        }
        army[0][0x270/4]=P(&recon);
        for (U k=0;k<3;++k) {
            for (auto n:allegiance[k]) words[k][(n>>5)-1]|=1u<<(n&31);
            U* set=army[0]+0xe0/4+k*8;
            set[0]=1;
            set[2]=P(words[k]);
            set[3]=P(words[k]+4);
        }
        for (auto& a:army) std::printf("%u ",Call(0x63d3f0,{P(a+2),P(army[0]+2)}));
        std::printf("%u\n",Call(0x63d3f0,{0,P(army[0]+2)}));
        for (U j=0;j<count;++j) {
            auto& u=units[j];
            Word(u.Obj()+0x198)=Id(j);
            Word(u.Obj()+0x19c)=P(bp+(j%4));
            Get(P(vm.wrapper),u.words+10,Name(j).c_str());
            space.Add(u.Entity(),j==5 ? 0x200:0x100);
        }
        Word(plain.Obj()+0x1a8)=P(army[0]);
        space.Add(plain.Obj(),0x100);
        Point p{24,900,20};
        auto box=Bounds(p);
        space.Update(plain.Obj(),&p,&box);
        all.Init();
        for (U j=0;j<4;++j) {
            bp[j].ordinal=int(ordinal[j]);
            all.Add(ordinal[j]);
        }
        PutCategory(vm,sim.rules,"all",{32,33,130,191});
        PutCategory(vm,sim.rules,"even",{32,130});
        PutCategory(vm,sim.rules,"odd",{33,191});
        PutCategory(vm,sim.rules,"empty",{});
        Check(!vm.Top());
    }
    ~Original() {
        for (auto& u:units) {
            space.Remove(u.Entity());
            Release(u.words+10);
        }
        space.Remove(plain.Obj());
        all.Reset();
    }
    void Step(U i) {
        for (U j=0;j<count;++j) {
            U u=units[j].Obj(),f=Flags(i,j);
            Word(u+0x1b0)=P(army[ArmySlot(i,j)]);
            Word(u+0x18c)=(f&1)<<8;
            Word(u+0x1a8)=(f&2)<<7;
            Word(u+0x31c)=(f&4)<<17;
            Word(u+0xdc)=floats::Bits(f&8 ? .75f:1.f);
            auto p=Location(i,j);
            auto b=Bounds(p);
            std::memcpy(reinterpret_cast<void*>(u+8+0x24c),&b,sizeof b);
            Point zero{};
            struct { Point center;float radius; } sphere{p,.875f};
            Word(u+8+0x1d4)=Call(0x531110,{0,P(&sphere),P(&zero)},{P(shapes[j])});
            space.Update(u+8,&p,&b);
            recon.nodes[j].blip=f&16 ? 0:P(recon.tokens+j);
            U old=Word(u+12);
            auto blip=Call(0x67e510,{0,P(&recon)},{u});
            Check(Word(u+12)==old && blip==(j%7==6?0:recon.nodes[j].blip));
        }
        Check(!Call(0x67e510,{0,P(&recon)},{0}));
        Point point{24,0,20};
        entityset32::Set set;
        Check(Call(0x62d130,{},{P(&self),P(&set),P(&all),P(&point),floats::Bits(32.f),armyIndex[i%armyCount]})==P(&set));
        for (U p=set.start;p<set.end;p+=4) std::printf("%08x,",Word(Word(p)+0x190));
        for (U side=0;side<4;++side) for (U strict=0;strict<2;++strict)
            std::printf(" %u",Call(0x62d4a0,{},{P(&self),P(&all),P(&point),floats::Bits(32.f),strict,side}));
        auto from=LineStart(i),to=LineEnd(i);
        std::printf(" %u",Call(0x62d660,{0,P(&to),P(&from)},{P(&self),P(&all)}));
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        std::printf(" %u %s\n",i,Result(vm).c_str());
    }
};
} // namespace aiarea

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    spatial32::Prepare();
    Call(0x10671e0);Call(0x10677f0);
    Call(0x1067a50);
    aibrain32::Bind(0x106d1d0,0x106d1f0);
    aibrain32::Describe();
    return aiarea::Run<aiarea::Original>(argc,argv);
}
