#include "script_task.h"
#include "blueprint_types.h"
#include "../motorser_fixture.h"

namespace motorser {
using namespace bvser32;
struct Original {
    static inline U base,fall,sink;
    script32::State vm;
    U root[2]{P(vm.wrapper),Lookup(0x1530854)};
    U live[18]{},other[15]{};

    static void Setup() {
        scripttask32::Setup();
        for (U f:{0x783090,0x7830c0,0x783130,0x7830f0,
                  0x7835c0,0x7835f0,0x784040,0x783620,0x783710,0x783740,0x7840a0,0x783770,
                  0x784de0,0x784e10,0x7852b0,0x784e40,0x784f30,0x784f60,0x785310,0x784f90,
                  0x1078bc0,0x1078be0,0x1078e20,0x1078e40,0x1078e80,
                  0x1078f30,0x1078f50,0x1078f90,0xb661b0}) Call(f);
        base=bptest::Describe(0x154e240,4);
        Check(base==Call(0x76b190));
        fall=bptest::Describe(0x155044c,0x48);
        sink=bptest::Describe(0x155062c,0x3c);
        Check(fall==Call(0x7831f0) && fall==Call(0x784020));
        Check(sink==Call(0x784a30) && sink==Call(0x785290));
        for (U t:{base,fall,sink}) {
            bptest::ReleaseType(t);
            U temp[26]{};
            Call(0xb5cb00,{0,P(temp)});
            temp[0]=Word(t);
            if (t!=base) Call(t==fall?0x7835b0:0x784dd0,{P(temp)});
            Call(t==fall?0x783570:t==sink?0x784d90:0x783020,{0,0,0,0,P(temp)});
            Check(temp[0]==0x131f4a4);
            if (t==base) continue;
            U storage[6]{0,0,0,0,0,1},ref[2]{};
            Call(t==fall?0x784370:0x785590,{0,0,0,0,P(storage)});
            Check(storage[0] && storage[1]==t && storage[4]==1 && storage[5]);
            Call(t==fall?0x784380:0x7855a0,{storage[0],0,0,0,P(ref)});
            Check(ref[0]==storage[0] && ref[1]==t && Call(0x76af40,{},{P(ref)})==storage[0]);
            if (t==fall) Check(Call(0x7846c0,{},{P(ref)})==storage[0]);
            Call(Word(t+0x50),{},{storage[0]});
            Call(t==fall?0x783fe0:0x785250,{},{P(temp)});
            Check(taskcounts32::Count(t==fall?0x784190:0x7853b0)==1);
            Call(t==fall?0x784000:0x785270);
        }
    }
    static void Finish() {
        Check(!taskcounts32::Count(0x784190) && !taskcounts32::Count(0x7853b0));
        for (U f:{0x10ad540,0x10ad510,0x10ad4b0,0x10ad460,0x10ad430,0x10ad3d0,0x10ad1e0,0x10ad180}) Call(f);
        scripttask32::Finish();
    }
    void Run(const std::string& code) {
        Check(!vm.Run(code.c_str()) && !vm.Top());
    }
    Original() {
        Call(0x783370,{},{P(live)});
        Call(0x784ba0,{},{P(other)});
        for (U p:{P(live),P(other)}) {
            U t=p==P(live)?fall:sink,ref[2]{};
            Call(Slot(p+4,1),{0,p+4},{P(ref)});
            Check(ref[0]==p && ref[1]==t && Call(Slot(p+4,0),{0,p+4})==t);
        }
        Run(init);
        scripttask32::Attach(vm,P(live)+4,"current");
        Run(name);
    }
    ~Original() {
        Call(0x784c40,{},{P(other)});
        Call(0x783420,{},{P(live)});
    }
    static void Set(U p,const Data& d,bool falling) {
        Word(p+0x38)=floats::Bits(falling?d.heading:d.speed);
        if (falling) {
            Word(p+0x3c)=floats::Bits(d.angle);
            Word(p+0x40)=floats::Bits(d.speed);
            Word(p+0x44)=d.uprooted;
        }
    }
    static void Expect(U p,const Data& d,bool falling) {
        Check(Word(p+0x38)==floats::Bits(falling?d.heading:d.speed));
        if (falling) Check(Word(p+0x3c)==floats::Bits(d.angle) && Word(p+0x40)==floats::Bits(d.speed)
                           && (Word(p+0x44)&255)==U(d.uprooted));
    }
    void Save(FILE* f,const Data& d) {
        Writer a(f);
        Call(0xb67050,{P(root),0,0,0,0,P(&a)});
        U owner[2]{};
        if (d.i%2) Check(Call(0x7848e0,{0,0,0,0,0,P(&a)},{P(live),P(owner)})==P(&a));
        else Call(0x784950,{},{P(&a),P(live),P(owner)});
        for (U p:{P(live),P(other)}) {
            bool first=p==P(live);
            Set(p,d,first);
            if (d.i%3==0) a.Write(first?fall:sink,reinterpret_cast<void*>(p));
            else Call(first?(d.i%3==1?0x7843c0:0x7846b0):(d.i%3==1?0x7855e0:0x7857e0),{p,0,0,0,0,P(&a)});
        }
        U buf[18]{},p=d.HasOwned()?P(buf):0;
        if (p) {
            Call(d.Fall()?0x783370:0x784ba0,{},{p});
            Set(p,d,d.Fall());
        }
        if (d.i%3==0) Check(Call(0x76a780,{P(owner),p},{P(&a)})==P(&a));
        else if (d.i%3==1) Check(Call(0x769bf0,{P(&p),P(owner)},{P(&a)})==P(&a));
        else Call(0x76a120,{P(&p),P(owner),0,0,0,P(&a)});
        if (p) Call(Slot(p,2),{0,p},{0});
    }
    void Load(FILE* f,const Data& d) {
        Reader a(f);
        Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(root)});
        U owner[2]{};
        if (d.i%2) Check(Call(0x7848a0,{P(&a)},{P(live),P(owner)})==P(&a));
        else Call(0x784920,{0,0,0,0,P(&a)},{P(live),P(owner)});
        for (U p:{P(live),P(other)}) {
            bool first=p==P(live);
            if (d.i%3==0) a.Read(first?fall:sink,reinterpret_cast<void*>(p));
            else Call(first?(d.i%3==1?0x7843b0:0x7846a0):(d.i%3==1?0x7855d0:0x7857d0),{P(&a),p});
            Expect(p,d,first);
        }
        U p=0,storage[6]{};
        if (d.i%3) {
            Call(0x785590,{0,0,0,0,P(storage)});
            p=storage[0];
        }
        if (d.i%3==0) Check(Call(0x76a710,{P(owner),0,0,0,0,P(&a)},{P(&p)})==P(&a));
        else if (d.i%3==1) Check(Call(0x769990,{P(&a),0,0,0,P(&p)},{P(owner)})==P(&a));
        else Call(0x76a0f0,{0,0,0,0,P(&p),P(&a)},{P(owner)});
        Check(bool(p)==d.HasOwned());
        if (p) {
            U t=d.Fall()?fall:sink;
            Check(Call(Slot(p+4,0),{0,p+4})==t);
            Expect(p,d,d.Fall());
            Call(Word(t+0x50),{},{p});
        }
        U L=vm.Get();
        Call(0xecf870,{},{L,P("current")});
        Call(0x4267e0,{0,P(live+9)});
        Call(0x4709a0,{},{L,U(-10002)});
    }
};
} // namespace motorser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return motorser::Cases<motorser::Original>(argc,argv);
}
