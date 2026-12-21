#include "manip_probe.h"
#include "../slavelua_fixture.h"

namespace maniptest {
struct Original final : OriginalRig {
    using OriginalRig::OriginalRig;
    pose32::Pose previous{pose};

    static void Setup() {
        Register();
        for (U f:{0x10670c0,0x1075e20,0x1075e40,0x1075e60,0x1075e80,0x1075ec0,0x1075ed0,0x1075ee0}) Call(f);
        Descriptors();
        type=bptest::Describe(0x154b858,0x98);
        Check(Call(0x722b60)==type);
        U buf[0x98/4]{},ref[2]{};
        Call(0x7235d0,{},{P(ref),P(buf)});
        Check(ref[0]==P(buf) && ref[1]==type);
        Check(!buf[32] && buf[33]==Bits(1) && !buf[34] && !buf[35] && !buf[36] && !buf[37]);
        Call(0x723630,{},{P(buf)});
        Call(0x7235b0,{},{0});
    }
    static void Done() {
        Cleanup(0x722c60);
        Call(0x10aabd0);Call(0x10aab70);Call(0x109c6d0);
        Unregister();
    }
    void Save(FILE* f) {
        gpg::Matrix3 a{},b{},value{};
        Matrices(k,a,b);
        Check(Call(0x723bc0,{0,P(&a),P(&b)},{P(&value)})==P(&value));
        Show(value);
        Writer ar(f);
        Bind(ar,false);
        U x=New();
        Word(x+0x70)=P(actor);Word(x+0x74)=P(sim);
        Byte(x+0x78)=bool(k&4);Word(x+0x80)=k-2;
        for (U i=0;i<5;++i) Word(x+0x84+4*i)=Bits(Value(k+i));
        if ((k&3)==2) Call(0x723ae0,{0,0,0,0,0,P(&ar)},{x});
        else if (k&1) ar.Write(type,reinterpret_cast<void*>(x));
        else Call(0x722d20,{},{P(&ar),x});
        Call(0x7235b0,{},{x});
    }
    void Load(FILE* f) {
        Reader ar(f);
        Bind(ar,true);
        U x=New();
        if ((k&3)==2) Call(0x723a40,{P(&ar),x});
        else if (k&1) ar.Read(type,reinterpret_cast<void*>(x));
        else Call(0x722d10,{},{P(&ar),x});
        Check(Word(x+0x70)==P(actor) && Word(x+0x74)==P(sim));
        Check(Word(x+0x80)==k-2);
        for (U i=0;i<5;++i) Check(Word(x+0x84+4*i)==Bits(Value(k+i)));
        Call(0x723ba0,{0,x+16},{1});
    }
    void Create() {
        actor[2]=previous.p;
        CreateRig(setup);
        Emit(Word(m+0x80));Emit(Word(Word(m+0x50)));Emit(Word(m+0x94));
    }
    void Tick(U j) {
        if (auto* action=Action(j)) blueprint32::Run(vm,action);
        U first=Word(m+0x50);
        if (j==7) Byte(first+5)&=0x7f;
        if (j==9) Byte(first+5)|=0x80;
        U source=pose32::Bone(previous.p,Word(m+0x80));
        std::memcpy(&Word(source+28),Frame(k,j),16);
        Call(0x722f80,{0,m});
        Emit(Byte(m+4));
        for (U i=0;i<5;++i) Emit(Word(m+0x84+i*4));
        U b=pose32::Bone(pose.p,Word(first));
        Emit(Byte(b+0x60));
        for (U offset:{28,56}) for (U i=0;i<4;++i) Emit(Word(b+offset+4*i));
    }
};
} // namespace maniptest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return maniptest::Cases<maniptest::Original>(argc,argv,"slavelua32.tmp");
}
