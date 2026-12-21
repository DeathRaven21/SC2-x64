#include "script_task.h"
#include "unit_runtime.h"
#include "../unit_economy_fixture.h"

namespace unitecon {
using bvser32::Word;
inline unsigned char& Byte(U p) {return *reinterpret_cast<unsigned char*>(p);}

struct Army {
    U* vt;
    U raw[33]{};
    static U __thiscall Economy(Army* self) { Show(0xe0);return P(self->raw); }
    Army() {
        static U methods[10]{};
        methods[9]=P(reinterpret_cast<void*>(Economy));vt=methods;
        Check(Call(0x8a2f60,{P(raw)})==P(raw));
    }
    ~Army() { Call(0x8a31b0,{0,P(raw)}); }
};
struct Original {
    script32::State vm;
    unit32::Unit unit;
    Army army;
    U u=unit.Obj(),bp[0x560/4]{},b=P(bp),e=P(army.raw);
    U prior[8]{},need[3]{};
    Original() {
        Call(0x4fb060,{},{unit.Entity()});unit32::SetupEntity(unit.Entity(),true);
        Check(!vm.Run(script));scripttask32::Attach(vm,unit.Entity(),"actor");
        Word(u+0x19c)=b;Word(u+0x1b0)=P(&army);
        Check(Call(0x8a5240,{P(prior),P(need)},{e})==P(prior));
    }
    void Prepare(const Values& v) {
        Byte(u+0x18c)=!v.built;Byte(u+0x18d)=!v.live;Byte(b+0x554)=v.natural;
        for (U j=0;j<5;++j) Word(u+0x6e4+4*j)=Bits(v.rates[j]);
        for (U j=0;j<2;++j) Word(b+0x544+4*j)=Bits(v.storage[j]);
    }
    void Supply(const Values& v) {
        U request=Word(u+0x824);
        Check(request);
        for (U j=0;j<3;++j) Word(request+20+4*j)=Bits(v.available[j]);
    }
    void Consumption(bool on) { Call(0x79dd50,{0,on,u}); }
    void Production(bool on) { Call(0x79df00,{on,u}); }
    void Tick() { Call(0x79df40,{},{u}); }
    void Trace() {
        U request=Word(u+0x824),storage=Word(u+0x81c);
        Check(prior[0]==e+0x7c && Word(e+0x80)==P(prior));
        if (request) {
            Check(Word(e+0x7c)==request && Word(request)==P(prior) &&
                  prior[1]==request && Word(request+4)==e+0x7c);
        } else Check(prior[1]==e+0x7c);
        Show(Byte(u+0x9a9));Show(Byte(u+0x9b4));Show(Word(u+0x828));
        Show(request!=0);Show(storage!=0);
        if (request) for (U j=0;j<6;++j) Show(Word(request+8+4*j));
        if (storage) for (U j=0;j<3;++j) Show(Word(storage+4+4*j));
        for (U j=0;j<9;++j) Show(Word(u+0x3a8+4*j));
        for (U j=2;j<14;++j) Show(army.raw[j]);
        Check(!vm.Top());
    }
    void Release() {
        static unsigned calls=0;
        if (++calls&1) Call(0x7a2140,{u+0x81c,0});
        else {
            Call(0x7a2120,{u+0x81c});
            Word(u+0x81c)=0;
        }
        Call(0x7a2120,{u+0x81c}); // An empty owner contributes no storage.
        for (U j=8;j<14;++j) Check(!army.raw[j]);
        U request=Word(u+0x824);
        Call(0x401eb0,{request});Call(0xbbc8a0,{},{request});
        Call(0x401eb0,{P(prior)});
        Check(Word(e+0x7c)==e+0x7c && Word(e+0x80)==e+0x7c);
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
        Call(0x4fb400,{},{unit.Entity()});
    }
};
} // namespace unitecon

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    int result=unitecon::Cases<unitecon::Original>(argc,argv);
    scripttask32::Finish();
    return result;
}
