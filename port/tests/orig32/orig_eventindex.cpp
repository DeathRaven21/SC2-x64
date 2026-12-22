#include "engine_stats.h"
#include "vector_unwind.h"
#include "../eventindex_fixture.h"

namespace eventindex {
using vector32::Read;
struct Original {
    U events[3]{},flags[3]{},targets[7]{};
    Original() {
        Call(0x9394b0,{0,0,0,0,P(events)});
        U head=flags[1]=Call(0x5167b0);
        auto* node=reinterpret_cast<U*>(head);
        node[0]=node[1]=node[2]=head;
        *reinterpret_cast<unsigned char*>(head+0x2d)=1;
    }
    U Size() const { return events[2]; }
    static U Hint(const U* tree,U hint,U advance) {
        if (hint==~0u) return tree[1];
        U node=Read(tree[1]);
        for (U i=0;i<hint%(tree[2]+1);++i) Call(advance,{0,0,P(&node)});
        return node;
    }
    void Add(U seed,U hint) {
        U item[5]{U(Key(seed))},node=0;
        Call(0x938e60,{0,P(item+1)},{seed%6});
        for (U j=0;j<seed%6;++j) {
            U id=Link(seed,j);
            reinterpret_cast<U*>(item[2])[j]=id?P(targets+id-1):0;
        }
        item[3]=item[2]+4*(seed%6);
        U pos=Hint(events,hint,0x93a8a0);
        Check(Call(0x937b30,{P(events),0,0,0,P(&node)},{pos,P(item)})==P(&node));
        Check(Read(node+12)==item[0]);
        Show((Read(node+24)-Read(node+20))/4);
        Call(0x9374d0,{0,0,0,0,P(item)});
        Check(!item[2] && !item[3] && !item[4]);
        struct FlagItem { stats32::Text name; U value; } flag{};
        auto name=Name(seed);
        flag.name.capacity=15;
        Call(0x405770,{0,P(&flag)},{P(name.data()),U(name.size())});
        flag.value=seed&1;
        pos=Hint(flags,hint,0x93a7c0);
        Check(Call(0x937560,{P(flags),0,0,0,P(&node)},{pos,P(&flag)})==P(&node));
        auto& key=*reinterpret_cast<const stats32::Text*>(node+12);
        Check(std::string(key.c_str(),key.size)==name);
        Show(Read(node+40)&255);
        Call(0x937480,{0,0,0,0,P(&flag)});
        Check(flag.name.capacity==15 && !flag.name.size && !flag.name.small[0]);
    }
    void Erase(U index) {
        U node=Hint(events,index,0x93a8a0),next=0;
        Check(Call(0x93a2b0,{},{P(events),P(&next),node})==P(&next));
        Show(next==events[1]?~0u:Read(next+12));
    }
    void Trace() const {
        U h=events[1],root=Read(h+4);
        if (Size()) {
            Check(Call(0x93aa00,{root})==Read(h));
            Check(Call(0x93a9e0,{root})==Read(h+8));
            U right=Read(root+8);
            if (right!=h) {
                Call(0x93a590,{0,root},{P(events)});
                Check(Read(h+4)==right && Read(right)==root);
                Call(0x93a5e0,{0,right},{P(events)});
                Check(Read(h+4)==root && Read(root+8)==right);
            }
        }
        Show(Size());
        for (U node=Read(h);node!=h;Call(0x93a8a0,{0,0,P(&node)})) {
            Show(Read(node+12));Show((Read(node+24)-Read(node+20))/4);
            for (U p=Read(node+20);p!=Read(node+24);p+=4) {
                U target=Read(p);
                Show(target?(target-P(targets))/4+1:0);
            }
        }
        h=flags[1];
        root=Read(h+4);
        Check(Call(0x93a990,{root})==Read(h));
        Check(Call(0x93a970,{root})==Read(h+8));
        Show(flags[2]);
        for (U node=Read(h);node!=h;Call(0x93a7c0,{0,0,P(&node)})) {
            auto& key=*reinterpret_cast<const stats32::Text*>(node+12);
            Flag(key.c_str(),key.size,Read(node+40)&255);
        }
    }
    ~Original() {
        Call(0x937c90,{0,P(events)},{Read(events[1]+4)});
        Call(0x96bc50,{0,P(flags)},{Read(flags[1]+4)});
        for (U head:{events[1],flags[1]}) Call(0xbbc8a0,{},{head});
    }
    static void Cleanup() {
        vector32::Cleanup(0x93a670,{0x93a6f3});
        vector32::Cleanup(0x93a1b0,{0x93a221});
    }
};
} // namespace eventindex

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return eventindex::Cases<eventindex::Original>(argc,argv);
}
