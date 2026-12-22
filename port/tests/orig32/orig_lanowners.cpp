#include "lan_provider.h"
#include "../lanowners_fixture.h"

namespace lanowners {
using namespace lanprovider;
struct Original {
    U tree[3]{};
    U sequence;
    explicit Original(U i):sequence(i) {
        Check(Call(0xaf7b30,{0,0,0,0,P(tree)})==P(tree));
        Check(tree[1] && !tree[2]);
    }
    ~Original() {
        Call(sequence%2?0xaf67d0:0xaf7b60,{P(tree)});
        Check(!tree[1] && !tree[2]);
    }
    U Count() const { return tree[2]; }
    void Emplace(Key key,U id,float when,const std::string& name) {
        alignas(8) U entry[0x1c0/4]{},pair[0x1c8/4]{},copy[0x1c8/4]{},out[2]{};
        Check(Call(0xaf7790,{0,0,0,0,P(entry)})==P(entry));
        std::memcpy(entry,&when,4);
        U game=P(entry)+8;
        Word(game+0x14)=id;
        Call(0x405770,{0,game+0x48},{P(name.data()),U(name.size())});
        gsmgame::Option(game,name);
        Check(Call(0xaf7d30,{P(entry),P(&key),0,0,P(pair)})==P(pair));
        Call(0xaf77a0,{P(entry)});
        Check(Call(0xaf8b00,{P(pair),0,0,0,P(copy)})==P(copy));
        Call(0xaf77b0,{P(pair)});
        Check(Call(0xaf7ba0,{P(copy),0,0,0,P(out)},{P(tree)})==P(out));
        Call(0xaf77c0,{P(copy)});
        std::printf(" +%u.%x",out[1]&255,Word(out[0]+0x34));
    }
    U At(U index) {
        U it=Word(tree[1]);
        for (U j=0;j<index;++j) Call(0xaf8a10,{0,0,P(&it)});
        return it;
    }
    void Erase(U first,U last) {
        U result=0,end=At(last);
        Check(Call(0xaf8120,{0,0,0,0,P(tree)},{P(&result),At(first),end})==P(&result));
        Check(result==end);
    }
    void Show() {
        U head=tree[1],root=Word(head+4);
        if (tree[2]) {
            Check(Call(0xaf8980,{root})==Word(head+8));
            Check(Call(0xaf89a0,{root})==Word(head));
        }
        std::printf(" size%u",tree[2]);
        for (U it=Word(head);it!=head;Call(0xaf8a10,{0,0,P(&it)})) {
            Check(Word(it+0xec)==1);
            float when;
            std::memcpy(&when,reinterpret_cast<void*>(it+24),4);
            Item((Key(Word(it+20))<<32)|Word(it+16),Word(it+0x34),when,sti32::strings::Text(it+0x68));
        }
    }
    void DropSocket(bool live) {
        U ptr=live?P(&socketObject):0;
        Call(0xaf7cc0,{P(&ptr)});
    }
};
} // namespace lanowners
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    lanprovider::Prepare();
    return lanowners::Run<lanowners::Original>(argc,argv);
}
