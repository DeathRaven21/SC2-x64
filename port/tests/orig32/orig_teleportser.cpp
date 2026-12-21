#include "command_build.h"
#include "../teleportser_fixture.h"

namespace teleportser {
using bvser32::Word;
using cmdlist32::Bind;
static U types[3];
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    unit32::Unit passenger,source;
    cmdlist32::Command command;
    U raw[0xb70/4]{0x1381b24};
    U u=passenger.Obj(),v=source.Obj(),sim=P(raw),result=0;
    Original() { Word(u+0x1ac)=Word(v+0x1ac)=sim; }
    static void Init() {
        cmdbuild32::Register();
        for (U f:{0x6f9f60,0x6fa080}) {
            U h=Call(f);
            Check(h==0x18da4b4 && Word(h+12)==0x6f9f40 && Word(h+16)==0x6f9f50);
            Call(f==0x6f9f60?0x6f9f90:0x6f9fc0);
            Check(Word(h+4)==h+4 && Word(h+8)==h+4);
        }
        for (U f:{0xb5d550,0xb6fe20,0xb703a0,0xb700d0,0xb70300,
                  0x1067060,0x10670c0,0x1067330,0x10671e0,
                  0x106fe10,0x106fe30,0x106fe70,0x106fe90,
                  0x1071350,0x1071370,0x10713b0,0x10713d0,0x1074470,0x1074490,0xb661b0}) Call(f);
        types[0]=bptest::Describe(0x1547c80,0x44);
        types[1]=bptest::Describe(0x1547ca8,0x3c);
        types[2]=bptest::Describe(0x1549510,0x7c);
        Check(Call(0x6fa100)==types[2]);
        Check(Word(types[0]+0x48)==0x6cd280 && Word(types[1]+0x48)==0x6cd3d0);
        constexpr U loads[]{0x6cba50,0x6cc650,0x6f9f40},saves[]{0x6cba60,0x6cc660,0x6f9f50};
        for (U i=0;i<3;++i) {
            U t=types[i];
            Check(Word(t+28)==loads[i] && Word(t+20)==saves[i]);
            Call(Word(t+0x50),{},{0});
        }
        U funcs[26]{};
        Call(0x6fa060,{P(funcs)});
        for (U j:{18,20,21,23}) Check(funcs[j]==Word(types[2]+j*4));
        funcs[18]=funcs[20]=funcs[21]=funcs[23]=0;
        Call(0x6fa0e0,{P(funcs)});Call(0x6fa0f0,{P(funcs)});
        for (U j:{18,20,21,23}) Check(funcs[j]==Word(types[2]+j*4));
        U blank[0x7c/4];
        std::memset(blank,0xaa,sizeof(blank));
        Check(Call(0x6f95c0,{0,0,0,0,P(blank)})==P(blank));
        Check(blank[0]==0x136a3a4 && !blank[12] && blank[18]==~0u && !blank[20]);
        Check(blank[22]==0xaaaaaaaau && blank[30]==0xaaaaaaaau);
        Call(0x6d3e00,{},{P(blank)});
    }
    static void Finish() {
        for (U i=0;i<4;++i) {
            U t=types[i>2?2:i],tmp[26]{};
            Call(0xb5cb00,{0,P(tmp)});tmp[0]=Word(t);
            if (i<2) Call(i?0x6cdb20:0x6cd840,{},{P(tmp)});
            else Call(0x6f9f30,{P(tmp)});
            Check(tmp[12]-tmp[11]==20 && Word(tmp[11]+4)==cmdbuild32::taskType);
            if (i==3) Call(0x6f9ef0,{0,0,0,0,P(tmp)});
            else Call(i==0?0x6cb9a0:i==1?0x6cc5a0:0x6f9e90,{0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
        }
        for (U t:types) bptest::ReleaseType(t);
        for (U f:{0x10a9bf0,0x10a9b90,0x10a8a10,0x10a89b0,0x10a8980,0x10a8920,
                  0x10a7720,0x10a76c0,0x10a7690,0x10a7680,
                  0x109c910,0x109c6d0,0x109c640}) Call(f);
        cmdbuild32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool read) {
        Bind(a,read,u,cmdqueue32::unitType);Bind(a,read,sim,cmdbuild32::simType);
        Bind(a,read,v,cmdqueue32::unitType);Bind(a,read,command.Addr(),cmdlist32::command);
        Bind(a,read,P(&result),cmdbuild32::resultType);
    }
    void Fields(U p,U n,bool save) {
        Trial d(n);
        auto assign=[&](U off,U value) {
            if (save) Word(p+off)=value;
            else Check(Word(p+off)==value);
        };
        auto flag=[&](U off,bool value) {
            if (save) Byte(p+off)=value;
            else Check(Byte(p+off)==value);
        };
        assign(0x1c,u);assign(0x20,sim);assign(0x24,n%6);assign(0x28,P(&result));assign(0x2c,n%4);
        U weak=p+(d.kind==2?0x50:0x30);
        if (save && (d.flags&2)) Call(0x630860,{weak,0,0,0,v});
        Check(Word(weak)==(d.flags&2?v+4:0));
        if (d.kind==2) {
            assign(0x30,n%4);
            if (save && (d.flags&16)) Call(0x664000,{p+0x34,v+8});
            Check(Word(p+0x34)==(d.flags&16?v+12:0));
            for (U i=0;i<3;++i) assign(0x3c+4*i,floats::Bits(Component(n,i+4)));
            assign(0x48,d.duration);flag(0x4c,d.flags&64);assign(0x58,d.flags&32?command.Addr():0);
            for (U i=0;i<4;++i) assign(0x5c+4*i,floats::Bits(Component(n,i)));
            assign(0x6c,d.Cell());flag(0x70,d.flags&4);flag(0x71,d.flags&8);
            assign(0x74,d.elapsed);assign(0x78,d.duration);
        } else {
            flag(0x38,d.flags&4);
            if (!d.kind) { flag(0x39,d.flags&8);assign(0x3c,d.elapsed);assign(0x40,d.duration); }
        }
    }
    void Run(FILE* file,U n,bool read) {
        Trial d(n);
        U storage[0x7c/4],ref[2]{},type=types[d.kind];
        if (d.heap) Call(Word(type+0x48),{},{P(ref)});
        else {
            std::memset(storage,n&2?0x55:0xaa,sizeof(storage));
            Call(Word(type+0x54),{},{P(ref),P(storage)});
            Check(ref[0]==P(storage));
        }
        U p=ref[0];
        Check(p && ref[1]==type && !Word(p+0x1c) && !Word(p+0x20) && !Word(p+0x28));
        if (d.kind==2) {
            for (U i=0x30;i<0x48;i+=4) Check(!Word(p+i));
            Check(Word(p+0x48)==~0u && !Byte(p+0x4c) && !Word(p+0x50) && !Word(p+0x54));
            // The x86 shell only initializes the target and teleporter. Test
            // untouched bytes in the known placement buffer, never heap residue.
            if (!d.heap) for (U i=0x58;i<0x7c;++i) Check(Byte(p+i)==(n&2?0x55:0xaa));
        } else {
            Check(!Word(p+0x30) && !Word(p+0x34) && !Byte(p+0x38));
            if (!d.kind) Check(!Byte(p+0x39) && !Word(p+0x3c) && !Word(p+0x40));
        }
        if (read) {
            bvser32::Reader a(file);
            Roots(a,true);
            if (!d.mode) a.Read(type,reinterpret_cast<void*>(p));
            else if (d.kind==2 && d.mode<3) Call(d.mode==1?0x6fa7c0:0x6fa590,{p},{P(&a)});
            else Call(Word(type+28),{},{P(&a),p,0,0});
        } else {
            Fields(p,n,true);
            bvser32::Writer a(file);
            Roots(a,false);
            if (!d.mode) a.Write(type,reinterpret_cast<void*>(p));
            else if (d.kind==2 && d.mode<3) Call(d.mode==1?0x6fa7d0:0x6fa5a0,{p},{P(&a)});
            else Call(Word(type+20),{},{P(&a),p,0,0});
        }
        Fields(p,n,false);
        if (d.kind==2) Word(p+0x24)=4;
        else {
            Byte(p+0x38)=1;
            if (!d.kind) Byte(p+0x39)=0;
        }
        result=0;
        Call(Word(type+(d.heap?0x50:0x5c)),{},{p});
        Check(!Word(v+4) && !Word(v+12) && result==1);
    }
    void Save(FILE* f,U n) { Run(f,n,false); }
    void Load(FILE* f,U n) { Run(f,n,true); }
};
} // namespace teleportser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return teleportser::Cases<teleportser::Original>(argc,argv,"teleportser32.tmp");
}
