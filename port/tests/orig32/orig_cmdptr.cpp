#include "dispatch_map.h"

namespace dispatchmap {
using namespace dispatch32;

static void Slots(bool task,U n) {
    auto fn=task?0x654830u:0x6548b0u;
    auto desc=task?0x1541f04u:0x1541f24u;
    auto t=Call(fn);
    Check(t && t==Call(fn) && t==bptest::Describe(desc,4));
    Check(Word(t+0x60)==1 && !Word(t+0x5c));
    auto idx=Call(Slot(t,7),{0,t});
    Check(idx==t+100 && idx==Call(Slot(t,6),{0,t}));
    bptest::ReleaseType(t);
    U object[0x180/4]{task?0x13649b0u:0x137b770u};
    U otherType=task?commandType:taskType;
    auto call=[&](U i) { return Word(t+0x48+i*4); };
    for (U i=0;i<n;++i) {
        U p=i%3?P(object):0,ref[2]{},other[2]{};
        Check(Call(task?0x6566f0:0x6568e0,{},{P(ref),P(&p)})==P(ref));
        Check(ref[0]==P(&p) && ref[1]==t);
        Check(Call(task?0x6568b0:0x656a60,{},{P(ref)})==P(&p));
        Check(Call(task?0x655f50:0x655f90,{P(&p),0,0,0,P(other)})==P(other));
        Check(ref[0]==other[0] && ref[1]==other[1]);
        reftest::Text text;
        Call(Slot(t,4),{0,t},{P(&text),P(ref)});
        Pointer({reftest::Data(text),text.size},reinterpret_cast<void*>(p),task);
        Check(Call(Slot(idx,1),{0,idx},{P(&p)})==U(p!=0));
        U target[2]{};
        Check(Call(Slot(idx,0),{0,idx},{P(target),P(&p),0})==P(target));
        Check(target[0]==p && target[1]==(task?taskType:commandType));
        Check(Call(task?0x655e40:0x655e80,{p,0,0,0,P(other)})==P(other));
        Check(target[0]==other[0] && target[1]==other[1]);
        U source[]={p,target[1],0,0,1},slot=P(object);
        Call(Slot(idx,3),{0,idx},{P(&slot),P(source)});
        Check(slot==p);
        source[1]=otherType;
        Call(Slot(idx,3),{0,idx},{P(&slot),P(source)});
        Check(!slot);
        U out[2]{};
        Check(Call(call(0),{},{P(out)})==P(out) && out[0] && out[1]==t);
        Call(call(2),{},{out[0]});
        Check(Call(call(1),{},{P(out),P(ref)})==P(out) && Word(out[0])==p && out[1]==t);
        Call(call(2),{},{out[0]});
        slot=P(object);
        Check(Call(call(3),{},{P(out),P(&slot)})==P(out) && out[0]==P(&slot) && out[1]==t && slot==P(object));
        Check(Call(call(4),{},{P(out),P(&slot),P(ref)})==P(out) && out[0]==P(&slot) && out[1]==t && slot==p);
        Check(Call(call(4),{},{P(out),0,P(ref)})==P(out) && !out[0] && out[1]==t);
        std::putchar(10);
    }
}
} // namespace dispatchmap

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    dispatch32::InitMap();
    for (bool task:{true,false}) dispatchmap::Slots(task,argc>1?std::atoi(argv[1]):256);
    dispatch32::EndMap();
}
