#include "blueprint.h"
#include "../blueprint_fixture.h"

namespace blueprint {
using namespace blueprint32;
struct Driver {
    script32::State vm;
    Spec spec;
    Blueprint bp{};
    void Metadata() {
        U t=Lookup(0x1534e9c);
        Check(t==0x18d0b48 && Word(t+8)==sizeof(bp));
        Check(Word(t+0x30)-Word(t+0x2c)==20 && Word(Word(t+0x2c)+4)==Lookup(0x151ca8c));
        std::puts(reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})));
        for (U p=Word(t+0x3c);p!=Word(t+0x40);p+=20) {
            U field=Word(p+4);
            std::printf("%s %s %d %s\n",reinterpret_cast<char*>(Word(p)),
                        reinterpret_cast<char*>(Call(Slot(field,3),{0,field})),Word(p+12),
                        Word(p+16) ? reinterpret_cast<char*>(Word(p+16)) : "");
        }
        U copy[25]{};
        Call(0xb5cb00,{0,P(copy)});
        copy[0]=Word(t);
        Call(0x55b240,{0,P(copy)});
        Call(0x55b280,{0,P(copy)},{0});
        Check(!copy[15] && !copy[11]);
    }
    void Make(const std::string& name) {
        bp.Init(spec,name);
        U ref[2]{};
        Call(0x55b7e0,{P(&bp),0,0,0,P(ref)});
        Check(ref[0]==P(&bp) && ref[1]==0x18d0b48);
        Call(0x55b810,{},{P(ref),0});
        Check(!ref[0] && ref[1]==0x18d0b48);
    }
    void Trace() {
        std::printf("%d %s;%s;%s;%d",int(Word(Call(0x5488b0)+0x24)),bp.id.c_str(),bp.description.c_str(),
                    bp.source.c_str(),bp.ordinal);
    }
    void Run(const std::string& src) { blueprint32::Run(vm,src); }
    std::string Result() { return blueprint32::Result(vm); }
    void Load() { bp.Load(vm); }
    void Fetch() {
        U obj[5]{};
        Check(Call(0x55b530,{0,0,0,0,P(&bp),P(obj)},{P(vm.wrapper)})==P(obj));
        Set(vm.Get(),obj,"value");
        Release(obj);
        Check(!vm.Top());
        std::printf(" %d,%d",spec.calls,spec.last);
    }
    void Drop(bool slot) {
        if (slot) Call(0x55b460,{0,P(&bp)},{0});
        else Call(0x547430,{},{P(&bp)});
        Check(!Word(Call(0x5488b0)+0x24));
    }
};
} // namespace blueprint
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    int rc=blueprint::Run<blueprint::Driver>(argc>1 ? std::atoi(argv[1]) : 256);
    Call(0x109e6a0);
    return rc;
}
