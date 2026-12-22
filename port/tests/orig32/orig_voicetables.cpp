#include "bvser.h"
#include "vector_length.h"
#include "../voicetables_fixture.h"

namespace voicetables {
using bvser32::Word;
struct Tree {
    U proxy=0,head=0,size=0;
    bool players;
    explicit Tree(bool configs):players(configs) {
        if (!players) {
            Check(Call(0xa9b8a0,{0,0,0,0,P(this)})==P(this));
            return;
        }
        head=Call(0xa9d220);
        Word(head)=Word(head+4)=Word(head+8)=head;
        *reinterpret_cast<unsigned char*>(head+0x25)=1;
    }
    ~Tree() {
        Call(players?0xa99aa0:0xa99a70,{P(this)});
        Check(!size && !head);
    }
    U Find(U uid) const {
        U result=0;
        Check(Call(players?0xa9be10:0xa9bc40,{P(&result),P(this)},{P(&uid)})==P(&result));
        return result;
    }
    U Next(U pos) const {
        Call(players?0xa9cd90:0xa9ce10,{0,0,P(&pos)});
        return pos;
    }
    U Prev(U pos) const {
        Call(players?0xa9d2a0:0xa9d320,{0,0,P(&pos)});
        return pos;
    }
    U At(U n) const {
        auto node=Word(head);
        while (n--) { Check(node!=head);node=Next(node); }
        return node;
    }
    void Erase(U first,U last) {
        U begin=At(first),end=At(last),after=0;
        Check(Call(players?0xa9cb10:0xa9c7c0,{0,0,0,0,P(this),P(&after)},{begin,end})==P(&after));
        Check(after==end);
    }
};
// These two insertions save EBP 0x4c bytes below the SEH record,
// then reuse the register for their fourth argument.
__attribute__((naked)) static void __stdcall CaptureLimit(U,U) {
    __asm__ volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tcall _CaptureVectorLengthError\n\t"
                     "movl %fs:0,%esp\n\tmovl -0x4c(%esp),%ebp\n\tpopl %eax\n\t"
                     "movl %eax,%fs:0\n\taddl $8,%esp\n\tret");
}
struct Original {
    Tree players{true},buffers{false};
    U Size() const { return players.size; }
    void Insert(U uid,U seed,U hint) {
        U pair[]{uid,seed,~seed,uid,0,Flags(seed)};
        U result[2]{};
        Check(Call(0xa9bd20,{P(&players)},{P(result),P(pair)})==P(result));
        Check(result[0]==players.Find(uid));
        Print(result[1]&255);
        if (hint) {
            U node=hint==1?Word(buffers.head):hint==2?buffers.head:buffers.At(buffers.size/2);
            U value[]{uid,0};
            Check(Call(0xa9c030,{P(&buffers),0,0,0,P(result)},{node,P(value)})==P(result));
            Check(result[0]==buffers.Find(uid));
        }
        U slot=Call(0xa9b8d0,{P(&buffers),P(&uid)});
        Check(slot==buffers.Find(uid)+16 && !Word(slot));
    }
    void Trace() const {
        Check(players.size==buffers.size);
        Print(Size());
        U player=Word(players.head),buffer=Word(buffers.head);
        for (U i=0;i<Size();++i) {
            auto key=Word(player+12);
            Check(key==Word(buffer+12) && key==Word(player+24) && !Word(player+28));
            Print(key);
            Print(Word(player+16));Print(Word(player+20));Print(Word(player+32));
            auto a=players.Next(player),b=buffers.Next(buffer);
            Check(players.Prev(a)==player && buffers.Prev(b)==buffer);
            player=a;buffer=b;
        }
        Check(player==players.head && buffer==buffers.head);
    }
    void Erase(U first,U last) { players.Erase(first,last);buffers.Erase(first,last); }
    static void Limits() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(CaptureLimit));
        vector32::expectedMessage="map/set<T> too long";
        for (bool players:{false,true}) {
            U tree[]{0,0,players?0xaaaaaa9u:0x1ffffffeu};
            vector32::captured=false;
            Call(players?0xa9c3e0:0xa9c8b0,{0,0,0,0,0,P(tree)},{0,0,0,0});
            Check(vector32::captured);
        }
    }
};
} // namespace voicetables

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return voicetables::Run<voicetables::Original>(argc,argv);
}
