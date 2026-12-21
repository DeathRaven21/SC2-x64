#include "manip_probe.h"
#include "../thrustlua_fixture.h"

namespace maniptest {
struct Original final : OriginalRig {
    using OriginalRig::OriginalRig;
    U bp[0x300/4]{},motion[0x120/4]{};
    static void Setup() {
        Register();
        for (U f:{0x10670c0,0x1076390,0x10763b0,0x1076410,0x1076430,0x1076490,0x1076470,0x1076480}) Call(f);
        Descriptors();
        type=bptest::Describe(0x154be80,0xe8);
        Check(Call(0x727020)==type && Call(0x727000)==type && Call(0x728060)==type);
        U ops[26]{};
        for (U fn:{0x728080,0x728100,0x728110}) {
            Call(fn,{P(ops)});
            for (U index:{18u,20u,21u,23u}) Check(ops[index]==Word(type+4*index));
        }
        U temp[0xe8/4]{},ref[2]{};
        Call(0x7281c0,{},{P(ref),P(temp)});
        Check(ref[0]==P(temp) && ref[1]==type);
        Check(Call(0x7283d0,{P(temp),0,0,0,P(ref)})==P(ref));
        Check(ref[0]==P(temp) && ref[1]==type);
        Check(Call(0x728440,{},{P(ref)})==P(temp));
        Call(0x728220,{},{P(temp)});
        Call(0x7281a0,{},{0});
    }
    static void Done() {
        Cleanup(0x727110);
        Call(0x10aae10);
        Call(0x10aadb0);
        Unregister();
    }
    void Save(FILE* f) {
        Emit(Bits(float(CallF(0x7289c0,{},{Bits(Sample(k)),Bits(Sample(k+1))}))));
        Writer a(f);
        Bind(a,false);
        U x=New();
        Word(x+0x70)=P(actor);Word(x+0x74)=P(sim);
        Byte(x+0x78)=bool(k&4);
        Call(0x65a020,{x+0x80,k&1?u:0});
        Call(0x405770,{0,x+0x88},{P("Thruster"),8});
        Word(x+0xa4)=k-2;
        Byte(x+0xa8)=bool(k&2);
        for (U i=0;i<15;++i) Word(x+0xac+4*i)=Bits(Sample(k+i));
        if ((k&3)==2) Call(0x7282a0,{x,0,0,0,0,P(&a)});
        else if (k&1) a.Write(type,reinterpret_cast<void*>(x));
        else Call(0x7271d0,{},{P(&a),x});
        Call(0x7281a0,{},{x});
    }
    static void Values(U x) {
        Emit(Word(x+0xa4));Emit(Byte(x+0xa8));
        for (U i=0;i<15;++i) Emit(Word(x+0xac+4*i));
    }
    void Load(FILE* f) {
        Reader a(f);
        Bind(a,true);
        U x=New();
        if ((k&3)==2) Call(0x728290,{P(&a),x});
        else if (k&1) a.Read(type,reinterpret_cast<void*>(x));
        else Call(0x7271c0,{},{P(&a),x});
        Check(Word(x+0x70)==P(actor) && Word(x+0x74)==P(sim));
        Check(Word(x+0x80)==(k&1 ? u+4:0) && Word(x+0x9c)==8);
        Values(x);
        Call(0x7289b0,{0,x+16},{1});
    }
    void Create() {
        Byte(P(bp)+0x2d6)=bool(k&2);
        Word(u+0x19c)=P(bp);Word(u+0x758)=P(motion);
        Word(u+0xb0)=Bits(.25f);Word(u+0xb4)=Bits(1);Word(u+0xb8)=Bits(1.5f);
        CreateRig(setup);
        Check(Word(m+0x80)==u+4 && Word(m+0x9c)==(k&1?19u:8u));
        Values(m);
    }
    void Tick(U j) {
        if (auto* action=Action(j)) blueprint32::Run(vm,action);
        Frame d(k,j);
        std::memcpy(motion+0x30/4,&d.vx,12);
        std::memcpy(motion+0x114/4,&d.fx,12);
        motion[0x10c/4]=Bits(d.yaw);
        Byte(u+0x18d)=j==13;
        Call(0x7276b0,{0,m});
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
    return maniptest::Cases<maniptest::Original>(argc,argv,"thrustlua32.tmp");
}
