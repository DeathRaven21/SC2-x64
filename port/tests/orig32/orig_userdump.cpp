#include "blueprint.h"
#include "log_fixture.h"
#include "stream_fixture.h"
#include "../userdump_fixture.h"
static bool ScriptLine(int,int category,const std::string& text,const std::vector<std::string>&,int) {
    dumptest::Logged(category,text);
    return false;
}
namespace dumptest {
using bvser32::Word;
// Isolate the process-wide ostream. The callbacks decide whether to
// open, append, flush and close. No user-provided path reaches the OS.
static constexpr U stream=0x18f1cb8;
static U& File() { return Word(stream+0x50); }
static Result contents{};
static Sink sink{nullptr,&contents,false};
static U __thiscall Open(const char* path,U flags) {
    Check(flags==2);
    if (File() || !Opened(path)) return 0;
    File()=1;
    return stream+4;
}
static void __thiscall State(U* self,U flags,U reraise) {
    Check(P(self)==stream+0x54 && flags==2 && !reraise);
}
static U Flush() {
    // Flush is attempted even on a closed stream. In that case no
    // characters have been emitted, and no underlying file is present.
    Check(File() || contents.bytes.empty());
    if (File()) Written(contents.bytes);
    contents.bytes.clear();
    return stream;
}
static U Close() {
    Check(File()==1 && contents.bytes.empty());
    File()=0;
    Closed();
    return stream+4;
}
struct Original {
    script32::State vm;
    U prefs[29]{};
    Original() {
        static U base[2]{0,0x54};
        Word(stream)=P(base);
        Word(stream+0x54+0x28)=stream+4;
        reinterpret_cast<Stream*>(stream)->ios.sink=&sink;
        InitStreamOperators();
        HookJump(0x4f9100,(void*)Open);
        HookJump(0x4a2c10,(void*)State);
        HookJump(0x4e6d80,(void*)Flush);
        HookJump(0x4f9200,(void*)Close);
        Check(Call(0xac7f90,{},{P(prefs)})==P(prefs));
        Word(0x18f1c90)=P(prefs);
        for (U f:{0x1066560,0xacc9f0,0xaccac0,0xaccb40,0xaccc70}) Call(f);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),
                        reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        L_attach(0);
    }
    ~Original() {
        L_detach(0);
        Word(0x18f1c90)=0;
        Call(0xac8020,{0,P(prefs)});
    }
    std::string Eval(U i) {
        reftest::Text key;
        key.assign("test",4);
        Call(0xac8b60,{0,P(prefs)},{P(&key),i});
        blueprint32::Run(vm,Source(i));
        Check(!File() && !Call(0x41f670,{},{prefs[22]}));
        return blueprint32::Result(vm);
    }
};
} // namespace dumptest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    InitLog();
    (void)L_open; (void)L_close; (void)L_write; (void)Sync;
    return dumptest::Run<dumptest::Original>(argc,argv);
}
