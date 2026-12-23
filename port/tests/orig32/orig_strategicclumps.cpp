#include "bvser.h"
#include "session_storage.h"
#include "menu_vector_cleanup.h"
#include "../strategicclumps_fixture.h"

namespace strategicclumps {
using bvser32::Word;
struct Original {
    U raw[targets][3]{};
    Original() { Check(Call(0xc17f10)==0x18f4e10); }
    U Size() { return Call(0xc18170); }
    U Capacity() { return Call(0xc18140); }
    U Slot(U i) { return Word(0x18f4e14)+i*64; }
    U Head(U i) { return raw[i][2]; }
    U Next(U link) { return Word(link+4); }
    U Link(U row,U id) {
        U set=Slot(row),node=Word(set+4);
        for (U j=0;j<Word(set+8);++j) {
            Call(0xa30720,{0,0,P(&node)});
            if (Word(node+12)==P(raw[id])) return node+16;
        }
        return 0;
    }
    U Mask(U set) {
        U head=Word(set+4),node=head,mask=0;
        for (U j=0;j<Word(set+8);++j) {
            Call(0xa30720,{0,0,P(&node)});
            Check(node!=head);
            U id=(Word(node+12)-P(raw))/sizeof(raw[0]);
            Check(id<targets && (!Word(node+16) || Word(node+16)==P(raw[id]+2)));
            mask|=(Word(node+16)?0x101u:1u)<<id;
        }
        return mask;
    }
    U Row(U i) { return Mask(Slot(i)); }
    void Layout() {
        U pos=0,end=0;
        Call(0xc17f40,{P(&pos),0x18f4e10});
        Call(0xc17f50,{P(&end),0x18f4e10});
        U i=0;
        while (Call(0xc18120,{P(&pos),0,P(&end)})) {
            U p=Call(0xc18100,{P(&pos)});
            Check(p==Slot(i) && i++<Size());
            U id=Word(p+28);
            Put(id);
            Check((Word(p+12)&255)==(id&1) && Word(p+32)==P(raw[id%targets]));
            Check(Word(p+40)==id*3 && Word(p+44)==U(0)-id);
            Call(0xc18110,{P(&pos)});
        }
        Check(i==Size() && pos==end);
    }
    void Reserve(U n) { Check(Call(0xc18210,{n})&255); }
    void Add(U id,U bits) {
        U group[16]{};
        Call(0x9ca190,{0,P(group)});
        for (U j=0;j<targets;++j) if (bits&(1u<<j)) {
            U member[]{P(raw[j]),P(raw[j]+2),0},out[2]{};
            Call(0xa303f0,{P(group)},{P(out),P(member)});
            Check(out[1]&255);
        }
        group[3]=id&1;group[7]=id;group[8]=P(raw[id%targets]);
        group[10]=id*3;group[11]=U(0)-id;
        Call(0xc17f60,{0,P(group)});
        Call(id&1?0xc18d70:0xc18c80,{},{P(group)});
        Check(Row(Size()-1)==bits*0x101u);
    }
    void Insert(U pos,U source) {
        U out=0;
        Check(Call(0xc18180,{0,0,0,0,0,P(&out)},{Slot(pos),Slot(source)})==P(&out));
        Check(out==Slot(pos));
    }
    void Erase(U first,U last) {
        U out=0;
        Check(Call(0xc181c0,{},{P(&out),Slot(first),Slot(last)})==P(&out));
        Check(out==Slot(first));
    }
    void Expire(U i) {
        auto& head=raw[i][2];
        while (head) {
            U p=head;
            head=Word(p+4);
            Word(p)=Word(p+4)=0;
        }
    }
    void Copy(U index) {
        U block[3][16]{},extra[16]{};
        Check(Call(0xc18e20,{},{Slot(index),Slot(index+3),P(block),0,0})==P(block+3));
        Call(0xc18d20,{0,0,0,0,0,P(block)},{P(extra)});
        for (U j=0;j<3;++j) {
            Check(block[j][1]!=Word(Slot(index+j)+4));
            Put(Mask(P(block[j])));
            Put(block[j][7]);
            Call(0xc18c80,{},{P(block[j])});
        }
        Put(Mask(P(extra)));
        Put(extra[7]);
        Call(0xc18d70,{},{P(extra)});
    }
    void Clear() { Call(0xc18030);Check(Size()==0); }
    void Release() {
        Call(0xc17f30);
        Check(!Slot(0) && !Size() && !Capacity());
        for (auto& unit:raw) Check(!unit[2]);
    }
};
void Limits() {
    using namespace storage32;
    Check(Read(0xc18215)==0x3ffffff && Read(0xc183ac)==0x3ffffff);
    Calls(0xc1821b,0xc18610);
    Calls(0xc183b7,0xc18610);
    Check(!std::strcmp(reinterpret_cast<const char*>(Read(0xc18631)),"vector<T> too long"));
    Calls(0xc18673,0xf0dc2a);
    menu32::Cleanup(0xc18e20,{0xc18e94});
    Calls(0xc18ea1,0xc18c80);
    Calls(0xc18ca2,0x9ca100);
    Calls(0xc18d92,0x9ca100);
}
} // namespace strategicclumps
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    strategicclumps::Limits();
    return strategicclumps::Run<strategicclumps::Original>(argc,argv);
}
