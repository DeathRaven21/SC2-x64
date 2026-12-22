#include "gsm_player.h"
#include "custom_ai_options.h"
#include "../scgamecontainers_fixture.h"

namespace scgamecontainers {
using bvser32::Word;
static Byte& B(U p) { return *reinterpret_cast<Byte*>(p); }
struct Original {
    U storage[3]{};
    bool alternate;
    U Head() const { return storage[1]; }
    U Begin() const {
        U p=0;
        Call(0xc96800,{P(&p),P(storage)});
        Check(p==Word(Head()));
        return p;
    }
    // This map has no insertion site in the PC game. Supply a perfect
    // all-black tree of original nodes to exercise nonempty operations.
    U Fill(Trial t,U first,U last,U parent) {
        if (first==last) return Head();
        U n=(first+last)/2;
        U p=Call(0xc96d30);
        Check(p && !Word(p) && !Word(p+4) && !Word(p+8) && B(p+20)==1 && !B(p+21));
        Word(p+4)=parent;
        B(p+12)=Byte(t.Key(n));
        Word(p+16)=t.Player(n);
        Word(p)=Fill(t,first,n,p);
        Word(p+8)=Fill(t,n+1,last,p);
        return p;
    }
    explicit Original(Trial t):alternate(t.i&1) {
        Check(Call(0xc96130,{},{P(storage)})==P(storage));
        U head=Head();
        Check(head && B(head+21) && !storage[2] && Begin()==head &&
              Word(head+4)==head && Word(head+8)==head);
        U root=Word(head+4)=Fill(t,0,t.Size(),head);
        storage[2]=t.Size();
        if (!t.Size()) return;
        Word(head)=Call(0xc96ec0,{root});
        Word(head+8)=Call(0xc96ea0,{root});
        if (t.Size()>=3) {
            U pivot=Word(root+8);
            Call(0xc96e50,{0,root},{P(storage)});
            Check(Word(head+4)==pivot && Word(pivot)==root && Word(root+4)==pivot);
            Call(0xc96ee0,{0,pivot},{P(storage)});
            Check(Word(head+4)==root && Word(root+8)==pivot && Word(pivot+4)==root);
        }
    }
    ~Original() {
        if (alternate) Call(0xc96190,{P(storage)});
        else Call(0xc94620,{},{P(storage)});
        Check(!Head() && !storage[2]);
    }
    void List(Trial t) {
        U list[]{0,Call(0xc96310),0};
        constexpr U release[]{0xc969b0,0xc97250,0xc97350};
        for (U j=0;j<t.ListSize();++j) {
            alignas(8) U node[0xac/4]{};
            U p=P(node)+8;
            Call(0xa99820,{},{p});
            gsmplayer::Transfer(p,t.Entry(j),false);
            gsmplayer::Runtime(p,false);
            Call(0xc960c0,{p},{P(list)});
            Check(list[2]==j+1 && Word(Word(list[1]+4)+8+0x98)!=Word(p+0x98));
            Call(release[(t.i+j)%3],{},{P(node)});
            Check(!Word(p+0x54) && !Word(p+0x70) && !Word(p+0x8c));
        }
        U node=Word(list[1]);
        for (U j=0;j<t.ListSize();++j) {
            Check(node!=list[1]);
            U p=node+8;
            gsmplayer::Transfer(p,t.Entry(j),true);
            // List nodes initialize the bool itself, leaving padding unspecified.
            Check(B(p+8)==1 && B(p+0x3c)==1);
            auto& map=*reinterpret_cast<sti32::strings::RawMap*>(p+0x94);
            sti32::strings::Verify(map,{{"local","transient"}});
            Player(Word(p+16),Word(p+0x54));
            node=Word(node);
        }
        Check(node==list[1]);
        Call(0xc96080,{0,0,0,0,P(list)});
        Check(!list[1] && !list[2]);
    }
    U Next(U node) const {
        Call(0xc96f90,{0,0,P(&node)});
        return node;
    }
    U At(U n) const {
        U node=Begin();
        for (U j=0;j<n;++j) node=Next(node);
        return node;
    }
    void Emit(U node) const {
        if (node==Head()) Empty();
        else Item(B(node+12),Word(node+16));
    }
    void Lookup(Byte key) const {
        U node=0;
        Check(Call(0xc961d0,{0,0,0,0,P(storage),P(&key)},{P(&node)})==P(&node));
        Emit(node);
        Emit(Call(0xc96900,{P(storage),0,P(&key)}));
    }
    void LookupIndex(U n) const { Lookup(B(At(n)+12)); }
    void Dump() const {
        U node=Begin();
        std::printf(" #%u",storage[2]);
        if (storage[2]) {
            Check(Call(0xc96ec0,{Word(Head()+4)})==node);
            Check(Call(0xc96ea0,{Word(Head()+4)})==Word(Head()+8));
        }
        for (U j=0;j<storage[2];++j) {
            Check(node!=Head());
            Emit(node);
            node=Next(node);
        }
        Check(node==Head() && Next(node)==Head());
    }
    void Erase(U first,U last,bool single) {
        U out=0,begin=At(first),stop=At(last),before=storage[2];
        if (single) Check(Call(0xc96a10,{},{P(storage),P(&out),begin})==P(&out));
        else Check(Call(0xc96810,{0,0,0,0,P(storage),P(&out)},{begin,stop})==P(&out));
        Check(out==stop && storage[2]==before-(last-first));
        Emit(out);
    }
};
} // namespace scgamecontainers

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    customaioptions::MapCleanup(0xc96d30,0xc96db7);
    return scgamecontainers::Run<scgamecontainers::Original>(argc,argv);
}
