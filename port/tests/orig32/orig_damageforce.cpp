#include "damage_force.h"
namespace force {
struct Driver : World {
    void Step(const Trial& t) {
        Begin(t);
        U data[0x8c/4]{},d=P(data);
        Word(d+0x34)=t.method;
        if (t.source<3) Call(0x664000,{d+0x38,Obj(t.source)});
        Word(d+0x48)=Bits(t.inner);Word(d+0x5c)=Bits(t.amount);
        std::memcpy(&Word(d+0x50),&t.origin,12);
        SetText(d+0x60,category);
        Word(d+0x7c)=U(t.friendly)|(U(t.neutral)<<8)|(U(t.self)<<16);
        std::printf("%u ",Call(0x865410,{0,sim},{d}));
        Call(0x664000,{d+0x38,0});Call(0x4034a0,{0,d+0x60});
        Trace();
    }
};
} // namespace force
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    int rc=force::Run<force::Driver>(argc,argv);
    weaponvm::Finish();
    return rc;
}