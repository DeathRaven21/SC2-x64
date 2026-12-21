#include "manip_probe.h"
#include "../rotlua_fixture.h"

namespace maniptest {
struct Original final : OriginalRig {
    using OriginalRig::OriginalRig;
    static void Setup() {
        Register();
        for (U f:{0x1075c80,0x1075ca0,0x1075cc0,0x1075ce0,0x1075dd0,0x1075e00}) Call(f);
        for (U f=0x1075d20;f<0x1075dd0;f+=16) Call(f);
        Descriptors();
        type=bptest::Describe(0x154b6c8,0xa8);
        Check(Call(0x7206c0)==type);
        U temp[0xa8/4]{},ref[2]{};
        Call(0x722480,{},{P(ref),P(temp)});
        Check(ref[0]==P(temp) && ref[1]==type);
        Call(0x7224e0,{},{P(temp)});
        Call(0x722460,{},{0});
    }
    static void Done() {
        Cleanup(0x7207c0);
        Call(0x10aab20);
        Call(0x10aaac0);
        Unregister();
    }
    void Save(FILE* f) {
        Writer a(f);
        Bind(a,false);
        U x=New();
        Word(x+0x70)=P(actor);Word(x+0x74)=P(sim);
        Byte(x+0x78)=bool(k&4);
        Byte(x+0x80)=k&1;Byte(x+0x81)=bool(k&2);
        for (U i=0;i<8;++i) Word(x+0x84+4*i)=Bits(Initial(k+i));
        Word(x+0xa4)=k-1;
        if (k&1) a.Write(type,reinterpret_cast<void*>(x));
        else Call(0x720880,{},{P(&a),x});
        Call(0x722460,{},{x});
    }
    void Load(FILE* f) {
        Reader a(f);
        Bind(a,true);
        U x=New();
        if (k&1) a.Read(type,reinterpret_cast<void*>(x));
        else Call(0x720870,{},{P(&a),x});
        Check(Word(x+0x70)==P(actor) && Word(x+0x74)==P(sim));
        Check(Byte(x+0x80)==bool(k&1) && Byte(x+0x81)==bool(k&2));
        for (U i=0;i<8;++i) Emit(Word(x+0x84+4*i));
        Emit(Word(x+0xa4));
        Call(0x722b20,{0,x+16},{1});
    }
    void Create() { CreateRig(setup); }
    void Tick(U j) {
        if (auto* action=Action(j)) blueprint32::Run(vm,action);
        U first=Word(m+0x50),index=Word(first);
        Check(index<pose32::Count(pose.p));
        if (j==8) Byte(first+5)&=0x7f;
        if (j==9) Byte(first+5)|=0x80;
        Call(0x720b60,{0,m});
        Emit(Byte(m+4));Emit(Byte(m+0x80));Emit(Byte(m+0x81));
        for (U i=0;i<9;++i) Emit(Word(m+0x84+4*i));
        U b=pose32::Bone(pose.p,index);
        Emit(Byte(b+0x60));
        for (U i=0;i<4;++i) Emit(Word(b+28+4*i));
    }
};
} // namespace maniptest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return maniptest::Cases<maniptest::Original>(argc,argv,"rotlua32.tmp");
}
