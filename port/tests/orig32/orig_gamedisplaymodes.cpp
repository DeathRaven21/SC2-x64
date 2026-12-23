#include "session_storage.h"
#include "bvser.h"
#include "../gamedisplaymodes_fixture.h"

namespace modeorder {
using bvser32::Word;
struct Original {
    U proxy=0,head=0,count=0;
    struct Value { U vf=0x13b5e6c;Mode mode; };
    // These two cleanup records use zero flags. Inspect their catch-all
    // metadata, release and rethrow sites without crossing the x86 CRT.
    static void Cleanup(U constructor,U target,U release,U rethrow) {
        using vector32::Read;
        U info=Read(Read(constructor+6)+1);
        Check(Read(info)==0x19930522 && Read(info+12)==1);
        U block=Read(info+16),handler=Read(block+16);
        Check(Read(block+12)==1 && !Read(handler) && !Read(handler+4) && !Read(handler+8));
        Check(Read(handler+12)==target);
        storage32::Calls(release,0xbbc8a0);
        storage32::Calls(rethrow,0xf0dc2a);
    }
    static void Limits() {
        Cleanup(0xca3920,0xca3996,0xca399a,0xca39a6);
        Cleanup(0xca3e30,0xca3eb7,0xca3ebb,0xca3ec7);
        Check(vector32::Read(0xca319b)==0xffffffe);
    }
    Original() {
        if (trial&1) Call(0xca37e0,{0,0,0,0,P(this)});
        else Check(Call(0xca2b30,{},{P(this)})==P(this));
        Check(!count && head && Word(head+4)==head && Word(head)==head && Word(head+8)==head);
    }
    ~Original() {
        if (trial&2) Call(0xca2b90,{P(this)});
        else Call(0xc9f540,{},{P(this)});
        Check(!count && !head);
    }
    Mode Read(U node) const {
        Check(node!=head && Word(node+12)==0x13b5e6c);
        return {Word(node+16),Word(node+20),Word(node+24)};
    }
    U End() const {
        U result=0;
        Check(Call(0xca2bc0,{P(&result),P(this)})==P(&result) && result==head);
        return result;
    }
    bool Insert(Mode m) {
        Value value{0x13b5e6c,m};
        U output[2]{};
        U was=count;
        Check(Call(0xca2bd0,{0,0,0,0,P(&value)},{P(this),P(output)})==P(output));
        auto stored=Read(output[0]);
        Check(stored.width==m.width && stored.height==m.height && stored.refresh==m.refresh);
        Check(count==was+(output[1]&255));
        return output[1]&255;
    }
    void Find(Mode m) {
        Value value{0x13b5e6c,m};
        U found=0,last=End();
        Check(Call(0xca2ce0,{P(&value),P(this)},{P(&found)})==P(&found));
        bool same=Call(0xca2d50,{P(&found),0,P(&last)})&255;
        Check(same==(found==last));
        std::putchar(same?'n':'y');
        U lower=Call(0xca3810,{P(this),0,0,0,0,P(&value)});
        if (lower!=last) Print(Read(lower));
    }
    std::vector<U> Nodes() const {
        std::vector<U> nodes;
        U it=Word(head),last=End();
        while (Call(0xca3f10,{P(&it),0,P(&last)})&255) {
            Check(nodes.size()<count);
            nodes.push_back(it);
            U old=0;
            Check(Call(0xca3f00,{0,0,P(&it),0,P(&old)})==P(&old) && old==nodes.back());
        }
        Check(nodes.size()==count && it==last);
        if (count) {
            U root=Word(head+4);
            Check(Call(0xca4230,{root})==nodes.front() && Call(0xca4210,{root})==nodes.back());
        }
        for (U n=count;n;--n) {
            Call(0xca3f20,{0,0,P(&it)});
            Check(it==nodes[n-1]);
        }
        return nodes;
    }
    std::vector<Mode> Ordered() const {
        std::vector<Mode> result;
        for (U node:Nodes()) result.push_back(Read(node));
        return result;
    }
    void Erase(U first,U last) {
        auto nodes=Nodes();
        nodes.push_back(head);
        U result=0;
        Check(Call(0xca3720,{0,0,0,0,P(this),P(&result)},{nodes[first],nodes[last]})==P(&result));
        Check(result==nodes[last] && count+last-first==nodes.size()-1);
        if (result!=head) Print(Read(result));
    }
};
} // namespace modeorder
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return modeorder::Run<modeorder::Original>(argc,argv);
}
