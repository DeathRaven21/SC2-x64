#include "prefetch_fixture.h"
#include "script_state.h"

namespace prefetchtest {
static void Bind() {
    for (U init:{0x1065550,0x1065560,0x1065580,0x1065590,0x10655c0}) Call(init);
    U texture=Lookup(0x152d6d8),batch=Lookup(0x152dacc);
    for (auto name:{"arbitrary_group_name","models","anims","1","2"})
        Call(0x4d15c0,{0,0,P(name)},{texture});
    Call(0x4d15c0,{0,0,P("anims")},{batch});
    U type=Lookup(0x152f7f0),ref[2]{};
    Check(Call(Word(type+0x48),{},{P(ref)})==P(ref));
    Check(ref[1]==type && Word(type+8)==16 && !Word(ref[0]+4));
    Call(Word(type+0x50),{},{ref[0]});
    for (U entry:{0x18cd58c,0x18cd5b0,0x18cd5d4})
        std::printf("%s[%s]\n",reinterpret_cast<char*>(Word(entry+4)),
                    reinterpret_cast<char*>(Word(entry+12)));
}
static std::string Resolve(const char* name,const char* base) {
    reftest::Text path;
    Check(Call(0x4d58a0,{0,0,0,0,0,P(&path)},{P(name),P(base)})==P(&path));
    return {reftest::Data(path),path.size};
}
static void Evaluate(const std::string& script) {
    script32::State vm;
    for (U entry:{0x18cd58c,0x1527fe0,0x18cd5b0,0x18cd5d4})
        Call(Slot(entry,0),{0,entry},{P(vm.wrapper)});
    Check(vm.Top()==1);
    Call(0x426690,{},{vm.Get(),1});
    if (vm.Run(script.c_str())) {
        std::fprintf(stderr,"%s\n",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        std::abort();
    }
    Check(!vm.Top());
}
static void Finish() {
    Call(0x109ad90);
    Call(0x109add0);
}
} // namespace prefetchtest
#include "../prefetchset_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    prefetchtest::Run(argc>1 ? std::atoi(argv[1]) : 256);
}
