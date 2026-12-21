#include "platoon.h"
#include "../skirmcount_fixture.h"

namespace skirmcount {
using namespace platoon32;
struct Node {
    Node *left=this,*parent=this,*right=this;
    stats32::Text key{};
    int value=0;
    unsigned char color=1,nil=1;
};
static_assert(sizeof(Node)==48);
struct Original {
    script32::State vm;
    World world;
    Brain brain;
    Platoon platoon;
    U item[0x64/4]{};
    U bp[0x94/4]{};
    U manager[0xec/4]{};
    Node head;
    Original() {
        blueprint32::Run(vm,"p={OnDestroy=function(self) self.destroyed=true end}");
        platoon.Init(world,"group","hunt","type");
        platoon.Attach(vm,"p");
        item[1]=P(&brain);
        item[0x48/4]=P(bp);
        brain.At(0xd4)=P(manager);
        manager[0xe4/4]=P(&head);
        bp[0x90/4]=15;
        platoon.At(0xf8)=P(item);
        Check(Call(0x84bd80,{platoon.Obj()})==P(item));
        // Deliberately bad hints take the non-hinted fallback. Verify
        // duplicate keys, rotations and ordering in both directions.
        for (U k:{7,1,2,3,4,8,9,10,11,12,13,14,15,0,5,6,7}) {
            U pair[8]{},result=0;
            pair[6]=15;
            pair[7]=k+1;
            platoon32::Assign(P(pair),keys[k]);
            U hint=P(head.left);
            Call(0x9265c0,{P(manager)+0xe0,0,0,0,P(&result)},{hint,P(pair)});
            Check(result && Word(result+0x28)==k+1);
            Call(0x4034a0,{0,P(pair)});
        }
        U p=P(head.left);
        while (p!=P(&head)) {
            Show(Text(p+12),int(Word(p+0x28)));
            Call(0x9243c0,{0,0,P(&p)});
        }
        for (U j=0;j<16;++j) {
            Call(0x924360,{0,0,P(&p)});
            Show(Text(p+12),int(Word(p+0x28)));
        }
        Check(p==P(head.left));
        std::puts("");
        Clear(head.parent);
        head.left=head.right=head.parent=&head;
        manager[0xe8/4]=0;
    }
    void Clear(Node* node) {
        if (node==&head) return;
        Clear(node->left);
        Clear(node->right);
        Call(0x4034a0,{0,P(&node->key)});
        Call(0xbbc8a0,{},{P(node)});
    }
    ~Original() {
        brain.At(0xd4)=0;
        Clear(head.parent);
        Call(0x4034a0,{0,P(bp)+0x78});
    }
    void Switch(bool shared,const char* key) {
        item[0x44/4]=U(shared)<<8;
        platoon32::Assign(P(bp)+0x78,key);
    }
    void Add() { Call(0x947fa0,{0,0,0,0,P(item)}); }
    void Remove() { Call(0x947ff0,{0,0,0,0,P(item)}); }
    void Assign(bool hasBase) {
        auto base=hasBase ? P(&world):0;
        Call(0x91e870,{platoon.Obj(),base});
        Check(Call(0x84bd90,{platoon.Obj()})==base);
    }
    void Release(bool active) {
        platoon.At(0x12c)=active;
        Call(0x91e8a0,{platoon.Obj()});
    }
    void Destroy(bool active) {
        platoon.At(0x12c)=active;
        Call(0x841630,{platoon.Obj()});
    }
    void Walk(Node* node) {
        if (node==&head) return;
        Walk(node->left);
        Show(node->key.c_str(),node->value);
        Walk(node->right);
    }
    void Dump() {
        Show("local",int(item[0x5c/4]));
        Walk(head.parent);
    }
};
} // namespace skirmcount

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    return skirmcount::Run<skirmcount::Original>(argc,argv);
}
