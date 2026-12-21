#include "bvser.h"
#include "../transportbase_fixture.h"
#include <cstring>

namespace transportbase {
using bvser32::Word;
// Only the temporary allocations owned by the entries under test.
static U allocated=0;
static U Allocate(U size) {
    ++allocated;
    return P(std::calloc(size,1));
}
static void __cdecl Release(void* p) {
    Check(allocated!=0 && p);
    --allocated;
    std::free(p);
}
static void Link(U head,U p) {
    Word(p)=head;
    Word(p+4)=Word(head);
    Word(head)=p;
}
static void Empty(U p) { Word(p)=Word(p+4)=p; }
static void Tail(U head,U p) {
    U prev=Word(head);
    Word(p)=prev;
    Word(p+4)=head;
    Word(prev+4)=p;
    Word(head)=p;
}
static void Entry(U p,U i) {
    U size=i&1 ? 31:7;
    U name=(i&1) ? Allocate(size+1):p+4;
    if (i&1) Word(p+4)=name;
    std::memset(reinterpret_cast<void*>(name),'x',size);
    Word(p+20)=size;
    Word(p+24)=i&1 ? 31:15;
    if (U n=i%5) {
        Word(p+32)=Allocate(n*20);
        Word(p+36)=Word(p+40)=Word(p+32)+n*20;
    }
}
struct Original {
    void Bind(U i) {
        U first=0,before[2]{},after[2]{},entry[11],lock[4]{};
        if (i&1) Link(P(&first),P(before));
        std::memset(entry,0xcd,sizeof entry);
        Call(0x6a2330,{P(entry)});
        Check(!entry[0] && !entry[1]);
        Print(entry[2]);Print(entry[3]);
        U poseData[7];
        std::memcpy(poseData,entry+4,sizeof poseData);
        Print(poseData);
        if (i&2) Link(P(&first),P(entry));
        if (i&4) Link(P(&first),P(lock+2));
        if (i&8) Link(P(&first),P(after));
        Call(0x6a6cb0,{0,P(lock)});
        for (U p=first;p;p=Word(p+4)) {
            Check(p==P(before) || p==P(entry) || p==P(after));
            Print(U(p==P(before) ? 1:p==P(entry) ? 2:3));
        }
        Call(0x6a2380,{0,P(entry)});
        Check(first==((i&8) ? P(after):(i&1) ? P(before):0));
        for (U p=first;p;p=Word(p+4)) Print(U(p==P(before) ? 1:3));
        U bone[0x88/4]{},skeleton[5]{0,0,0,P(bone),P(bone)+sizeof bone};
        U pose[3]{0,0,(i&16) ? P(skeleton):0},owner=P(pose);
        for (int index:{-1,0,1,16}) {
            U p=Call(0x6a24d0,{P(&owner),U(index)});
            Check(!p || p==P(bone));
            Print(U(p!=0));
        }
    }
    void Events(U i) {
        U nodes[capacity][2]{},head[3]{};
        U n=(i/2)%(capacity+1);
        U kind=i%3,object=kind==2 ? Allocate(12):P(head);
        Empty(object+4);
        for (U j=0;j<n;++j) Tail(object+4,P(nodes[j]));
        if (kind) Check(Call(0x6a2450,{0,object},{kind-1})==object);
        else Call(0x6a2430,{0,object});
        if (kind!=2) Check(head[0]==0x136860c && head[1]==object+4 && head[2]==object+4);
        for (U j=0;j<n;++j) {
            Print(U(nodes[j][1]!=P(nodes[j])));
            Call(0x6a24b0,{P(nodes[j])});
        }
        Empty(P(head));
        for (U j=0;j<n;++j) Tail(P(head),P(nodes[j]));
        Call(0x6a24b0,{P(head)});
        for (U j=0;j<n;++j) {
            Print(U(nodes[j][1]!=P(nodes[j])));
            Call(0x6a24b0,{P(nodes[j])});
        }
        Check(!allocated);
    }
    void Storage(U i) {
        U pickup[0x54/4]{},sets[2]{};
        Empty(P(sets));
        Tail(P(sets),P(pickup+10));
        U count=i%12;
        U local=P(pickup+16);
        pickup[15]=local;
        pickup[12]=count>4 ? Allocate(4*count):local;
        pickup[13]=pickup[12]+count*4;
        pickup[14]=pickup[12]+4*(count>4 ? count:4);
        Call(0x6a6d00,{P(pickup)});
        Check(sets[0]==P(sets) && sets[1]==P(sets) && pickup[12]==local && pickup[13]==local);
        U entry[11]{};
        Entry(P(entry),i);
        Call(0x6a6c70,{0,0,0,0,P(entry)});
        Check(!entry[5] && entry[6]==15 && !entry[8] && !entry[9] && !entry[10]);
        U head=Allocate(60),table[3]{0,head,0};
        Word(head)=Word(head+4)=Word(head+8)=head;
        Word(head+56)=0x101;
        if (i&2) {
            U node=Allocate(60);
            Word(node)=Word(node+4)=Word(node+8)=head;
            Word(node+56)=1;
            Entry(node+12,i);
            Word(head)=Word(head+4)=Word(head+8)=node;
            table[2]=1;
        }
        Print(table[2]);Print(U(i%5));
        Call(0x6a6d40,{P(table)});
        Check(!table[1] && !table[2] && !allocated);
    }
};
} // namespace transportbase
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    for (auto fn:{0xbbc8a0,0xefe003}) HookJump(fn,reinterpret_cast<void*>(transportbase::Release));
    return transportbase::Run<transportbase::Original>(argc,argv);
}