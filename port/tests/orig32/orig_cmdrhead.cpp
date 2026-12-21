#include "cmdr_host.h"

namespace cmdr {
struct Head : Original {
    using Original::Original;
    void Begin() {
        U temp[0x4c/4]{};
        Check(Call(0x8c9460,{},{P(temp),root})==P(temp));
        Value(temp[0x40/4]==actor+4);
        Call(0x8c94c0,{0,0,P(temp)});
        Word(root+0x40)=18;
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==0x138522c && !(Word(task+0x48)&255));
        if (q.Kind()==19) Word(task+0x24)=2;
    }
    bool Step(int step) {
        Pending(step);
        int result=Call(0x8c9980,{0,task});
        Value(result);Value(Word(task+0x24));Value(Word(task+0x48)&255);
        Value(Word(task+0x40)==actor+4);
        Trace();
        U top=Word(Word(root+12)+16);
        Value(top!=task);
        if (top!=task) {
            Check(Word(top)==0x13853e8 && Word(top+0x40)==actor+4 && Word(top+0x28)==task+0x3c);
        }
        return top==task && result!=-1;
    }
};
} // namespace cmdr

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    int result=cmdr::Cases<cmdr::Head>(argc,argv);
    porder::Finish();
    return result;
}
