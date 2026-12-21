#include "manip_probe.h"
#include "../turnlua_fixture.h"

namespace maniptest {
struct Original final : OriginalRig {
    using OriginalRig::OriginalRig;
    U motion[0x30/4]{},agent[0x60/4]{};
    static void Setup() {
        Register();
        for (U f:{0x10670c0,0x10764c0,0x10764e0,0x1076500,0x1076520,
                  0x1076560,0x1076570,0x1076580,0x1076590}) Call(f);
        Descriptors();
        type=bptest::Describe(0x154c070,0xc0);
        Check(Call(0x728a30)==type);
        U temp[0xc0/4]{},ref[2]{};
        Call(0x729c80,{},{P(ref),P(temp)});
        Check(ref[0]==P(temp) && ref[1]==type);
        Check(!temp[32] && temp[35]==Bits(.25f) && !temp[36] && !temp[37] && temp[44]==Bits(1));
        Call(0x729ce0,{},{P(temp)});
        Call(0x729c60,{},{0});
    }
    static void Done() {
        Cleanup(0x728b20);
        Call(0x10aaec0);Call(0x10aae60);Call(0x109c6d0);
        Unregister();
    }
    void Save(FILE* f) {
        Writer a(f);
        Bind(a,false);
        U x=New();
        Word(x+0x70)=P(actor);Word(x+0x74)=P(sim);
        Byte(x+0x78)=bool(k&4);
        Call(0x65a020,{x+0x80,k&1?u:0});
        Word(x+0x88)=k-2;
        Word(x+0x8c)=Bits(Sample(k));Word(x+0x90)=Bits(Sample(k+1));
        Byte(x+0x94)=bool(k&2);
        for (U i=0;i<10;++i) Word(x+0x98+4*i)=Bits(Sample(k+i+2));
        if ((k&3)==2) Call(0x72a250,{0,0,0,0,0,P(&a)},{x});
        else if (k&1) a.Write(type,reinterpret_cast<void*>(x));
        else Call(0x728be0,{},{P(&a),x});
        Call(0x729c60,{},{x});
    }
    static void Values(U x) {
        Emit(Word(x+0x88));Emit(Word(x+0x8c));Emit(Word(x+0x90));Emit(Byte(x+0x94));
        for (U i=0;i<10;++i) Emit(Word(x+0x98+4*i));
    }
    void Load(FILE* f) {
        Reader a(f);
        Bind(a,true);
        U x=New();
        if ((k&3)==2) Call(0x72a0f0,{P(&a),x});
        else if (k&1) a.Read(type,reinterpret_cast<void*>(x));
        else Call(0x728bd0,{},{P(&a),x});
        Check(Word(x+0x70)==P(actor) && Word(x+0x74)==P(sim));
        Check(Word(x+0x80)==(k&1 ? u+4:0));
        Values(x);
        Call(0x72a3e0,{0,x+16},{1});
    }
    void Create() {
        Word(u+0x758)=P(motion);
        Word(u+0xb0)=Bits(.25f);Word(u+0xb4)=Bits(1);Word(u+0xb8)=Bits(1.5f);
        CreateRig(setup);
        Check(Word(m+0x80)==u+4);
        Values(m);
    }
    void Tick(U j) {
        if (auto* action=Action(j)) blueprint32::Run(vm,action);
        Frame d(k,j);
        std::memcpy(motion+0x18/4,&d.x,12);
        std::memcpy(agent+0x58/4,&d.fx,8);
        std::memcpy(reinterpret_cast<void*>(u+0xa0),&d.w,16);
        Word(u+0x768)=d.agent ? P(agent):0;
        Byte(u+0x18d)=j==13;
        if (j==17) Word(m+0x88)=U(-1);
        if (j==18) Word(m+0x88)=Word(Word(m+0x50));
        Call(0x729000,{0,m});
        Values(m);
        U b=pose32::Bone(pose.p,Word(Word(m+0x50)));
        Emit(Byte(b+0x60));
        for (U i=0;i<4;++i) Emit(Word(b+28+4*i));
    }
};
} // namespace maniptest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return maniptest::Cases<maniptest::Original>(argc,argv,"turnlua32.tmp");
}
