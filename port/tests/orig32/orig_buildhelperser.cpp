#include "build_helpers.h"
#include "../buildhelperser_fixture.h"

namespace buildhelperser {
using bvser32::Word;
using bvser32::Reader;
using bvser32::Writer;
using cmdlist32::Bind;
using buildhelper32::build;
using buildhelper32::repair;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    unit32::Unit builder,target;
    U raw[0xb70/4]{0x1381b24},sim=P(raw),u=builder.Obj(),t=target.Obj();
    static void Init() {
        buildhelper32::Register();
        Check(bptest::Describe(0x1547874,64)==build);
        Check(bptest::Describe(0x1547898,24)==repair);
        Check(Word(build+28)==0x6bf210 && Word(repair+28)==0x6bfdc0);
    }
    static void Finish() {
        for (U type:{build,repair}) {
            U temp[26]{};
            temp[0]=Word(type);
            Call(Word(temp[0]+8),{0,P(temp)},{0});
            Check(temp[0]==0x131f4a4);
        }
        buildhelper32::Finish();
    }
    Original() {
        Byte(u+0x18d)=1;
        Word(u+0x1ac)=Word(t+0x1ac)=sim;
    }
    struct Helpers {
        U main[16]{},second[6]{},a=P(main),b=P(second);
        Helpers() {
            Call(0x6bef70,{a});Call(0x6bfbd0,{b});
            Check(!Word(a+20) && Word(a+28)==floats::Bits(1) && Word(b+16)==floats::Bits(1));
        }
        ~Helpers() { Call(0x6bfc20,{},{b});Call(0x6bf050,{},{a}); }
    };
    template<class Archive> void Roots(Archive& archive,bool read) {
        Bind(archive,read,u,cmdqueue32::unitType);
        Bind(archive,read,sim,cmdbuild32::simType);
        Bind(archive,read,t,cmdqueue32::unitType);
    }
    void Fill(U p,U n,bool full) {
        Word(p)=u;Word(p+4)=n&8?0:sim;
        if (n&2) Call(0x630860,{p+8,0,0,0,t});
        Word(p+(full?20:16))=floats::Bits(Radius(n));
        Byte(p+(full?60:20))=bool(n&4);
    }
    void CheckBase(U p,U n,bool full) {
        Check(Word(p)==u && Word(p+4)==(n&8?0:sim));
        Check(Word(p+8)==(n&2?t+4:0));
        Check(Word(p+(full?20:16))==Increment(n));
        Check(Byte(p+(full?60:20))==bool(n&4));
    }
    void Save(FILE* file,U n) {
        Check(!Word(u+4) && !Word(t+4));
        Helpers h;
        Fill(h.a,n,true);Fill(h.b,n+3,false);
        Word(h.a+16)=0x80000000u;
        Word(h.a+24)=floats::Bits(X(n));Word(h.a+28)=floats::Bits(Y(n));
        auto mode=Mode(n);
        Call(0x405770,{0,h.a+32},{P(mode.c_str()),U(mode.size())});
        Writer w(file);Roots(w,false);
        for (U p:{h.a,h.b}) {
            U type=p==h.a ? build:repair;
            switch (n%3) {
            case 0: w.Write(type,reinterpret_cast<void*>(p));break;
            case 1: Call(p==h.a?0x6bf220:0x6bfdd0,{},{P(&w),p,~0u,0});break;
            case 2: Call(p==h.a?0x6c8e40:0x6c8fe0,{P(&w)},{p});break;
            }
        }
    }
    void Load(FILE* file,U n) {
        Check(!Word(u+4) && !Word(t+4));
        Helpers h;
        for (U p:{h.a,h.b}) Call(0x630860,{p+8,0,0,0,u});
        Reader r(file);Roots(r,true);
        for (U p:{h.a,h.b}) {
            U type=p==h.a ? build:repair;
            switch (n%3) {
            case 0: r.Read(type,reinterpret_cast<void*>(p));break;
            case 1: Call(p==h.a?0x6bf210:0x6bfdc0,{},{P(&r),p,~0u,0});break;
            case 2: Call(p==h.a?0x6c8d70:0x6c8f40,{P(&r)},{p});break;
            }
        }
        Check(!Word(u+4));
        CheckBase(h.a,n,true);CheckBase(h.b,n+3,false);
        Check(Word(h.a+16)==0x80000000u && Word(h.a+24)==floats::Bits(X(n)));
        auto& mode=*reinterpret_cast<reftest::Text*>(h.a+32);
        Check(Word(h.a+28)==floats::Bits(Y(n)) && std::string(reftest::Data(mode),mode.size)==Mode(n));
    }
};
} // namespace buildhelperser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdmoveser::Cases<buildhelperser::Original>(argc,argv,"buildhelperser32.tmp");
}
