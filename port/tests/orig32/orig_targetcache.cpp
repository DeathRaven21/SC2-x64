#include "spatial_entities.h"
#include "unit_runtime.h"
#include "unit_weapon.h"
#include "../targetcache_fixture.h"

namespace targetcache {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Node {
    Node *left,*parent,*right;
    U weak[2],key,value;
    unsigned char color=1,nil=0;
};
static_assert(sizeof(Node)==32);
struct Tree {
    U vt=0x136722c,proxy=0;
    Node* head=&end;
    U size=num,reserved[8]{},army=0;
    Node nodes[num]{},end{};
    Node* Make(U first,U last,Node* parent) {
        if (first==last) return head;
        U mid=(first+last)/2;
        auto* n=nodes+mid;
        n->parent=parent;n->left=Make(first,mid,n);n->right=Make(mid+1,last,n);
        return n;
    }
    Tree() {
        end.nil=1;end.left=nodes;end.right=nodes+num-1;
        end.parent=Make(0,num,head);
    }
};
struct Original {
    spatial32::Space space{64,64};
    Tree tree;
    unit32::Unit owner,units[count];
    U body[0x900/4]{},sim[0xb70/4]{},army[0x278/4]{0x137c9bc},other[3][3]{{},{0,0,1},{0,0,2}};
    U blips[num][0x780/4]{},perArmy[num][13]{},intel[count][12]{};
    U attacker[0xb0/4]{0x1367f84},a=P(attacker),wp[0x3c0/4]{};
    weaponunit32::Weapon weapon;
    U w=weapon.Obj(),u=owner.Obj(),v=u+0x8c8;
    Original() {
        Word(u+0x19c)=P(body);Word(u+0x1ac)=P(sim);Word(u+0x1b0)=P(army);
        Word(P(sim)+0x928)=P(&space);Word(u+0xb0)=Word(u+0xb8)=Bits(32);
        Word(a+0x40)=u;Word(a+0x90)=P(&w);Word(a+0x94)=P(&w)+4;
        Word(w+0x48)=P(wp);Byte(w+0x10c)=1;
        Word(P(army)+0x108)=P(army)+0x118;Word(P(army)+0x10c)=P(army)+0x11c;Word(P(army)+0x118)=4;
        Word(P(army)+0x1ec)=Bits(30);Word(P(army)+0x1f0)=Bits(31);
        Word(P(army)+0x1fc)=Bits(1.5f);Word(P(army)+0x200)=Bits(-2);
        Word(P(army)+0x270)=P(&tree);tree.army=P(army);
        for (U j=0;j<num;++j) {
            tree.nodes[j].key=Id(j/copies);tree.nodes[j].value=P(blips[j]);
            blips[j][0]=0x136715c;Word(P(blips[j])+0x190)=BlipId(j);
            Word(P(blips[j])+0x75c)=P(perArmy[j]);
        }
        for (U j=0;j<count;++j) {
            auto e=units[j].Entity();Word(e+0x190)=Id(j);Word(e+0x234)=P(intel[j]);
            space.Add(e,0x100);
            U first=Call(0x67e510,{0,P(&tree)},{units[j].Obj()});
            Check(first==(j+1<count?P(blips[j*copies]):0));
        }
        Check(Call(0x7a29d0,{},{v})==v);
    }
    void Resize() {
        U link[2]{};
        Call(0x65a020,{P(link),units[0].Entity()});
        for (U n:{3u,23u,2u,0u}) {
            Call(0x7a3f70,{n,v},{P(link)});
            Check(Word(v+4)-Word(v)==8*n);
            for (U j=0;j<n;++j) Check(Word(Word(v)+8*j)==link[0]);
            if (n==23) {
                U first=Word(v);
                Call(0x664000,{first+64,units[1].Entity()});
                Call(0x664000,{first+72,0});
                Call(0x7a4c00,{0,0,first+64},{v,first+24});
                Check(Word(v+4)==first+8*18 && Word(first+24)==units[1].Entity()+4 && !Word(first+32));
            }
        }
        Call(0x65a050,{0,P(link)});
        Check(!Word(units[0].Entity()+4));
    }
    void Prepare(const Sample& s) {
        Word(P(sim)+0x920)=s.tick;
        Word(u+0x848)=s.weapon?a:0;Byte(u+0x18c)=s.building;
        Word(P(body)+0x260)=Bits(s.radius);Word(w+0xc4)=Bits(s.shoot);
        Word(P(wp)+0x11c)=Bits(s.tracking);
        Word(P(army)+0x1f4)=s.rush;Word(P(army)+0x1f8)=Bits(s.protect);
        for (U i=0;i<num;++i) perArmy[i][1]=s.flags[i];
        for (U i=0;i<count;++i) {
            auto e=units[i].Entity();
            const auto& t=s.members[i];
            Byte(e+0x185)=t.dead;Byte(e+0x1a1)=t.destroyed;
            Word(e+0x1a8)=P(other[t.ally?2:1]);
            Byte(P(intel[i])+0x24)=t.available;Byte(P(intel[i])+0x25)=t.jammer;
            auto p=t.p;
            Point box[2]{{p.x-.5f,-1,p.z-.5f},{p.x+.5f,1,p.z+.5f}};
            space.Update(e,&p,box);
        }
    }
    void Refresh(U interval) {
        Check(Call(0x7a12e0,{0,0,0,0,u},{interval})==v);
        std::printf("%x/%u:",Word(u+0x978),(Word(v+8)-Word(v))/8);
        for (U link=Word(v);link!=Word(v+4);link+=8)
            std::printf("%x,",Word(Word(link)-4+0x190));
        std::putchar(' ');
    }
    ~Original() {
        Call(0x6eea60,{0,0,Word(v),0,Word(v+4)});
        Call(0x6323d0,{0,0,0,0,v});
        for (auto& e:units) { space.Remove(e.Entity());Check(!Word(e.Entity()+4)); }
        for (auto& b:blips) Check(!b[1]);
    }
};
} // namespace targetcache
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();spatial32::Prepare();
    return targetcache::Cases<targetcache::Original>(argc,argv);
}