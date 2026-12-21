#include "manip_probe.h"
#include "../storagelua_fixture.h"

namespace maniptest {
struct Original final : OriginalRig {
    using OriginalRig::OriginalRig;
    struct Army {
        U vt[10]{},methods=P(vt),economy=0,calls=0;
        static U __thiscall Get(U* self) { ++self[2];return self[1]; }
        Army() { vt[9]=P(reinterpret_cast<void*>(Get)); }
    } army;
    U economy[0x80/4]{};

    static void Setup() {
        Register();
        for (U f:{0x106be30,0x106be50,0x10762b0,0x10762d0,0x10762f0,
                  0x1076310,0x1076350,0x1076360}) Call(f);
        Descriptors();
        type=bptest::Describe(0x154bccc,0xb0);
        Check(Call(0x725dc0)==type);
        U buf[0xb0/4],ref[2]{};
        std::memset(buf,0x55,sizeof buf);
        Call(0x7268e0,{},{P(ref),P(buf)});
        Check(ref[0]==P(buf) && ref[1]==type);
        for (U i=32;i<43;++i) Check(!buf[i]);
        Call(0x726940,{},{P(buf)});
        Call(0x7268c0,{},{0});
    }
    static void Done() {
        Cleanup(0x725eb0);
        for (U f:{0x10aad30,0x10aacd0,0x10a4450,0x10a4440}) Call(f);
        Unregister();
    }
    void Save(FILE* f) {
        Writer ar(f);
        Bind(ar,false);
        U x=New();
        Word(x+0x70)=P(actor);Word(x+0x74)=P(sim);
        Byte(x+0x78)=bool(k&4);Word(x+0x80)=k&8?u:0;
        for (U i=0;i<9;++i) Word(x+0x84+4*i)=Bits(Value(k+i));
        Word(x+0xa8)=k%3;
        if ((k&3)==2) Call(0x726d50,{P(&ar)},{x});
        else if (k&1) ar.Write(type,reinterpret_cast<void*>(x));
        else Call(0x725f70,{},{P(&ar),x});
        Call(0x7268c0,{},{x});
    }
    void Load(FILE* f) {
        Reader ar(f);
        Bind(ar,true);
        U x=New();
        if ((k&3)==2) Call(0x726c10,{P(&ar)},{x});
        else if (k&1) ar.Read(type,reinterpret_cast<void*>(x));
        else Call(0x725f60,{},{P(&ar),x});
        Check(Word(x+0x70)==P(actor) && Word(x+0x74)==P(sim));
        Check(Word(x+0x80)==(k&8?u:0) && Word(x+0xa8)==k%3);
        for (U i=0;i<9;++i) Check(Word(x+0x84+4*i)==Bits(Value(k+i)));
        Call(0x726fb0,{0,x+16},{1});
    }
    void Show() {
        Check(Word(m+0x80)==u && Word(m+0xa8)==k%3);
        Emit(Byte(m+4));Emit(army.calls);
        for (U i=0;i<9;++i) Emit(Word(m+0x84+4*i));
        U b=pose32::Bone(pose.p,Word(Word(m+0x50)));
        Emit(Byte(b+0x60));
        for (U offset:{44,72}) for (U i=0;i<3;++i) Emit(Word(b+offset+4*i));
    }
    void Create() {
        Word(u+0x1b0)=P(&army.methods);
        CreateRig(setup);
        Show();
    }
    void Tick(U j) {
        U first=Word(m+0x50);
        if (j==7) Byte(first+5)&=0x7f;
        if (j==9) Byte(first+5)|=0x80;
        Sample s(k,j);
        Byte(u+0x18c)=s.building;
        army.economy=s.missing?0:P(economy);
        std::memcpy(economy+8,s.capacity,sizeof s.capacity);
        std::memcpy(economy+14,s.stored,sizeof s.stored);
        Call(0x726270,{0,m});
        Show();
    }
};
} // namespace maniptest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return maniptest::Cases<maniptest::Original>(argc,argv,"storagelua32.tmp");
}
