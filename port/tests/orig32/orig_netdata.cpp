#include "ai_brain_lua.h"
#include "neural.h"
#include "statvalues.h"
#include "../netdata_fixture.h"

namespace neural {
struct Original {
    script32::State vm;
    aibrain32::Brain brain;
    U sim[0xb70/4]{},rng[625]{},disk[0x60/4]{};
    U table[4]{0,0,0,P(reinterpret_cast<void*>(ResolveName))},vfs=P(table);
    U previous=Word(0x18ca488);
    Original() {
        for (U n:{0u,1u,7u,64u}) {
            U armyList[4]{};
            Check(Call(0x72b6d0,{0,0,0,0,n,P(armyList)})&1);
            Check(armyList[1]==armyList[2] && armyList[3]-armyList[1]==4*n);
            Call(0x72b710,{0,0,0,0,P(armyList)});
            Check(!armyList[1] && !armyList[2] && !armyList[3]);
        }
        Word(0x18ca488)=P(disk);
        disk[0x58/4]=P(&vfs);
        aibrain32::Apply(vm);
        blueprint32::Run(vm,init);
        brain.Attach(vm,"brain");
        Call(0x411580,{1234,0,P(rng)});
        brain.At(0xcc)=P(sim);
        sim[0x924/4]=P(rng);
        sim[0x8dc/4]=P(vm.wrapper);
    }
    ~Original() { Word(0x18ca488)=previous; }
    static stats32::Text* __thiscall ResolveName(void*,stats32::Text* out,const char* key,U info) {
        Check(!info);
        stats32::Init(*out,Resolve(key));
        return out;
    }
    static void __cdecl Once() {}
    static U __cdecl Open(const char* name,const char* mode) {
        Check(!std::strcmp(mode,"w"));
        return Begin(name) ? 1234:0;
    }
    static int __cdecl Write(U file,const char* format,...) {
        Check(file==1234);
        va_list args;
        va_start(args,format);
        int n=std::vprintf(format,args);
        va_end(args);
        return n;
    }
    static int __cdecl Close(U file) {
        Check(file==1234);
        Finish();
        return 0;
    }
    static void __cdecl Log(const char* format,...) {
        va_list args;
        va_start(args,format);
        std::vprintf(format,args);
        va_end(args);
        std::puts("");
    }
    std::string Script(const std::string& text) {
        blueprint32::Run(vm,text);
        return blueprint32::Result(vm);
    }
    void CheckState() {
        // The console command snapshots the army vector, preserving duplicates.
        U army[0x270/4]{0x137c9bc},entries[2]{P(army),P(army)};
        army[0x26c/4]=P(&brain);
        sim[0x938/4]=P(entries);
        sim[0x93c/4]=P(entries+step%3);
        Call(0x72b4a0,{},{P(sim),0,0,0,0});
        sim[0x938/4]=sim[0x93c/4]=0;
        Print(rng[624]);
        Print(brain.At(0x80));
        auto head=brain.At(0x7c);
        for (U p=Word(head);p!=head;Call(0x636180,{0,0,P(&p)})) {
            std::printf("[%s]",reinterpret_cast<stats32::Text*>(p+12)->c_str());
            DumpNetwork(Word(p+0x28));
        }
        std::puts("");
    }
};
} // namespace neural

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    using neural::Original;
    HookJump(0x47b920,reinterpret_cast<void*>(Original::Once));
    HookJump(0xf0124c,reinterpret_cast<void*>(Original::Open));
    HookJump(0xf01e92,reinterpret_cast<void*>(Original::Write));
    HookJump(0xf00d0b,reinterpret_cast<void*>(Original::Close));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Original::Log));
    aibrain32::Bind(0x106d3a0,0x106d3c0);
    aibrain32::Describe();
    return neural::DataCases<Original>(argc,argv);
}
