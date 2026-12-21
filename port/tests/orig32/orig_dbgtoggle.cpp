#include "bvser.h"
#include "console.h"
#include "script_state.h"
#include "vector_length.h"
#include "../dbgtoggle_fixture.h"

namespace dbgtoggle {
using bvser32::Word;
using bvser32::Slot;

struct Original {
    script32::State vm;
    U sim[0xb70/4]{},types[5]{},command;
    U root=P(sim)+0x9f0;
    U& Field(U offset) { return sim[offset/4]; }
    Original() {
        Call(0xb7f3f0,{P(sim)+0x58});
        Field(0x954)=0xff;
        Field(0x8dc)=P(vm.wrapper);
        Field(0x9f0)=Field(0x9f4)=root;
        for (U f:{0xb5edb0,0xb5ec70,0x1077050,0x1077070,0x1076c70,0x1076f90,
                  0x1076fe0,0x1077000,0x1077100,0x10770c0}) Call(f);
        U i=0;
        for (U d:{0x154c198,0x154c230,0x154c2a0,0x154c2c0,0x154c368}) {
            types[i]=bvser32::Lookup(d);
            Check(types[i] && Word(types[i]+0x48));
            ++i;
        }
        console32::TempText name("dbg");
        command=Call(0x861f70,{},{P(&name)});
        Check(command==0x18dc410 && Word(command+12)==0x7338e0 && !(Word(command+8)&255));
        Matches();
    }
    void Matches() {
        U v[4]{},p=P(v);
        for (U i=0;i<5;++i) Call(0x733ed0,{P(types+i),0,0,0,p});
        Check(v[2]-v[1]==20 && v[3]-v[1]==24);
        Check(Call(0x733ea0,{0,p})==5 && !Call(0x733eb0,{0,p}));
        for (U i=0;i<5;++i) Check(Word(Call(0x733ec0,{p,0,i}))==types[i]);
        Call(0x734210,{P(types+3)},{p,v[1]+4});
        Check(Word(v[1]+4)==types[3] && Word(v[1]+8)==types[1] && Word(v[1]+20)==types[4]);
        Call(0x734210,{P(types+1)},{p,v[2]});
        Call(0x734210,{P(types+2)},{p,v[2]});
        Check(Word(v[1]+24)==types[1] && Word(v[1]+28)==types[2]);
        Call(0x733e70,{0,0,0,0,p});
        Check(!v[1] && !v[2] && !v[3] && Call(0x733eb0,{0,p}));
    }
    ~Original() {
        while (Field(0x9f4)!=root) {
            U current=Field(0x9f4)-4;
            Call(Slot(current,2),{0,current},{1});
        }
        for (U type:types) Call(Slot(type,2),{0,type},{0});
        Call(0x10aba00);
        for (U offset:{0x90c,0x9fc,0xaac}) if (Field(offset)) Call(0xbbc8a0,{},{Field(offset)});
    }
    void Cheats(bool enabled) { *reinterpret_cast<unsigned char*>(P(sim)+0x906)=enabled; }
    void Direct(bool enabled) {
        Cheats(enabled);
        console32::TempArgs args;
        args.Push("dbg");
        args.Push("");
        Call(Word(command+12),{},{P(sim),P(&args),0,0,0});
    }
    void Execute(const char* line,bool enabled) {
        Cheats(enabled);
        Call(0x861fa0,{},{P(sim),P(line),0,0,0});
    }
    void Show() {
        for (U p=Field(0xaac);p!=Field(0xab0);p+=sizeof(console32::Text)) {
            std::printf("[%s]",reinterpret_cast<console32::Text*>(p)->c_str());
            Call(0x4034a0,{0,p});
        }
        Field(0xab0)=Field(0xaac);
        U count=0;
        for (U p=Word(root+4);p!=root;p=Word(p+4)) {
            Check(++count<=5 && Word(Word(p)+4)==p && Word(Word(p+4))==p);
            U type=Call(Slot(p-4,0),{0,p-4});
            std::printf(" %s",reinterpret_cast<const char*>(Call(Slot(type,3),{0,type})));
        }
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(digest)});
        floats::Print(digest);
    }
};
} // namespace dbgtoggle
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    int result=dbgtoggle::Run<dbgtoggle::Original>(argc,argv);
    console32::FinishCommands();
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0x7343d0);
    dbgtoggle::Check(vector32::captured);
    return result;
}
