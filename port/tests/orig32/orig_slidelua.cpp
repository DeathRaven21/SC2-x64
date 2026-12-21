#include "manip_probe.h"
#include "../slidelua_fixture.h"

namespace maniptest {
struct Original final : OriginalRig {
    using OriginalRig::OriginalRig;
    static void Setup() {
        Register();
        for (U f:{0x1076150,0x1076170,0x1076190,0x10761b0,0x1076260,0x1076290}) Call(f);
        for (U f=0x10761f0;f<0x1076260;f+=16) Call(f);
        Descriptors();
        type=bptest::Describe(0x154bb70,0xb0);
        Check(Call(0x723e10)==type);
        U temp[0xb0/4]{},ref[2]{};
        Call(0x725550,{},{P(ref),P(temp)});
        Check(ref[0]==P(temp) && ref[1]==type);
        Call(0x7255b0,{},{P(temp)});
        Call(0x725530,{},{0});
    }
    static void Done() {
        Cleanup(0x723f00);
        Call(0x10aac80);
        Call(0x10aac20);
        Unregister();
    }
    void Save(FILE* f) {
        Writer a(f);
        Bind(a,false);
        U x=New();
        Word(x+0x70)=P(actor);Word(x+0x74)=P(sim);
        Byte(x+0x78)=bool(k&4);
        Byte(x+0xa8)=bool(k&2);
        for (U i=0;i<10;++i) Word(x+0x80+4*i)=Bits(Initial(k+i));
        if (k&1) a.Write(type,reinterpret_cast<void*>(x));
        else Call(0x723fc0,{},{P(&a),x});
        Call(0x725530,{},{x});
    }
    void Load(FILE* f) {
        Reader a(f);
        Bind(a,true);
        U x=New();
        if (k&1) a.Read(type,reinterpret_cast<void*>(x));
        else Call(0x723fb0,{},{P(&a),x});
        Check(Word(x+0x70)==P(actor) && Word(x+0x74)==P(sim));
        Check(Byte(x+0xa8)==bool(k&2));
        for (U i=0;i<10;++i) Emit(Word(x+0x80+4*i));
        Call(0x725ce0,{0,x+16},{1});
    }
    void Create() {
        Word(pose.p+0x28)=Bits(Scale(k));
        CreateRig(setup);
    }
    void Tick(U j) {
        if (auto* action=Action(j)) blueprint32::Run(vm,action);
        U first=Word(m+0x50),index=Word(first);
        Check(index<pose32::Count(pose.p));
        if (j==8) Byte(first+5)&=0x7f;
        if (j==9) Byte(first+5)|=0x80;
        Emit(Byte(m+4));
        Emit(Call(0x724290,{0,0,0,0,m})&255);
        Call(0x724340,{0,m});
        Emit(Byte(m+4));Emit(Byte(m+0xa8));
        for (U i=0;i<10;++i) Emit(Word(m+0x80+4*i));
        U b=pose32::Bone(pose.p,index);
        Emit(Byte(b+0x60));
        for (U i=0;i<3;++i) Emit(Word(b+44+4*i));
    }
    void Finish() {
        blueprint32::Run(vm,destroy);
        Check(actor[4]==P(actor)+16 && actor[4]==actor[5]);
        std::printf(" %s",blueprint32::Result(vm).c_str());
        Call(0x4fb400,{},{u+8});
    }
};
} // namespace maniptest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return maniptest::Cases<maniptest::Original>(argc,argv,"slidelua32.tmp");
}
