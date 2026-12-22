#include "bvser.h"
#include "statvalues.h"
#include "../framequeue_fixture.h"

namespace framequeue {
using bvser32::Word;
using stats32::Text;
inline U Allocate(U size) {
    U p=Call(0xefe00e,{},{size});
    Check(p!=0);
    std::memset(reinterpret_cast<void*>(p),0,size);
    return p;
}
struct Original {
    U queue[8]{},sim[0x920/4]{};
    Original() { Check(Call(0x86e660,{0,0,0,0,P(queue)})==P(queue)); }
    ~Original() {
        if (Size()) Call(0x8696c0,{P(queue)});
        else Call(0x86f270,{P(queue)});
        Check(!queue[4] && !queue[5] && !queue[6] && !queue[7]);
    }
    static void CheckError() {
        for (U i=0;i<2;++i) {
            U original[4]{},copy[4]{};
            Check(Call(i ? 0x868ef0:0x868e90,{0,0,0,0,P(original)})==P(original));
            Check(Call(i ? 0x86f500:0x86f530,{0,P(copy)},{P(original)})==P(copy));
            Check(!std::strcmp(reinterpret_cast<const char*>(Call(0x868eb0,{0,P(copy)})),error));
            if (i) Call(0x868f30,{0,P(original)});
            else Call(0x868ee0,{0,P(original)});
            Call(i ? 0x868f10:0x868ec0,{0,P(copy)},{0});
        }
    }
    void History(U beat,U age) {
        U target=beat-age;
        sim[0x918/4]=beat;
        for (U j=0;j<4;++j) sim[0xb8/4+4*(target&127)+j]=target*17+j;
        U out[]{331,332,333,334};
        std::printf("%u/",Call(0x87b750,{0,0,P(out),0,P(sim)},{target})&255);
        floats::Print(out);
    }
    U Size() {
        U size=Call(0x86e800,{P(queue)});
        Check(bool(Call(0x86e810,{0,P(queue)})&255)==!size);
        return size;
    }
    void Push(U beat) {
        U p=Allocate(0x258);
        Check(Call(0x892150,{},{p})==p);
        Check(Word(p+0x1f4) && !Word(p+0x1f8) && !Word(p));
        Word(p)=beat;
        if (beat&1) {
            U army=Allocate(0x80);
            Word(p+0x28)=army;
            Word(p+0x2c)=Word(p+0x30)=army+0x80;
            stats32::Init(*reinterpret_cast<Text*>(army+4),armyName);
            stats32::Init(*reinterpret_cast<Text*>(army+0x20),"Player");
            U map=Allocate(12),head=Call(0x885270);
            Word(map+4)=head;
            Word(head)=Word(head+4)=Word(head+8)=head;
            *reinterpret_cast<unsigned char*>(head+0x31)=1;
            Word(p+0x128)=map;
            Word(p+0x12c)=Word(p+0x130)=map+12;
        }
        Call(0x86f230,{},{p});
        Call(0x86e6a0,{},{P(queue),p});
    }
    void Pop(U beat) {
        U first=Call(0x86f2b0,{P(queue)}),frame=0;
        Check(Word(Word(first))==beat);
        Check(Call(0x86e720,{0,0,0,0,P(queue)},{P(&frame)})==P(&frame));
        U p=Call(0x86e8e0,{0,P(&frame)});
        Check(!frame && Word(p)==beat);
        if (beat&1) Check(!std::strcmp(reinterpret_cast<const Text*>(Word(p+0x28)+4)->c_str(),armyName));
        Show(beat,(Word(p+0x2c)-Word(p+0x28))/0x80,Word(p+0x204),Word(p+0x20c),Word(p+0x208),Word(p+0x210));
        frame=p;
        Call(beat&2 ? 0x86e8b0:0x86e8f0,{P(&frame)});
    }
};
} // namespace framequeue

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return framequeue::Cases<framequeue::Original>(argc,argv);
}
