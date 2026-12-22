#include "blueprint.h"
#include "../objective_fixture.h"

namespace objective {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
inline const char* String(U p) { return reinterpret_cast<const char*>(p); }
inline std::string Get(U p) { return reinterpret_cast<stats32::Text*>(p)->c_str(); }
struct Original {
    script32::State vm;
    U slots[4][32]{};
    explicit Original(U i) {
        Call(0x108ee50);
        Call(0x10912b0);
        auto form=Word(0x1528298);
        for (auto action:{0xbf3d30u,0xbf3bc0u}) {
            Check(form && Word(form+20)==action);
            if (!i) std::printf(" %s %s %s",String(Word(form+4)),String(Word(form+8)),String(Word(form+12)));
            form=Word(form+16);
        }
        Check(!form);
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        Byte(0x18ca540)=i%7==3;
        for (U j=0;j<4;++j) Word(0x18f42c8+4*j)=P(slots[j]);
    }
    ~Original() {
        Call(0xbed810);
        Check(Word(0x18f4260)==Word(0x18f4264));
        Call(0x10bfed0);
        Call(0x10bee50);
        Check(!Word(0x18f4260) && !Word(0x18f43cc) && !vm.Top());
        for (U j=0;j<4;++j) Word(0x18f42c8+4*j)=0;
    }
    void Run(const std::string& code) { blueprint32::Run(vm,code); }
    std::string Value(U p) {
        if (!Word(p)) return "nil";
        blueprint32::Set(vm.Get(),reinterpret_cast<U*>(p),"v");
        Run(inspect);
        return blueprint32::Result(vm);
    }
    void Dump() {
        U start=Word(0x18f4260),end=Word(0x18f4264);
        std::printf(" (%u/%u:%08x:%u)",(end-start)/4,(Word(0x18f4268)-start)/4,Word(0x18f42c0),Byte(0x18f43c5));
        for (U p=start;p<end;p+=4) {
            U a=Word(p);
            Item(Get(a),Get(a+28),Get(a+56),Get(a+84),Get(a+112),Get(a+140),
                 int(Word(a+180)),int(Word(a+184)),int(Word(a+188)),Get(a+192),Get(a+220));
            U head=Word(a+172),node=Word(head);
            for (U k=0;k<Word(a+176);++k) {
                Check(node!=head);
                U t=node+16;
                Target(int(Word(node+12)),Get(t),Get(t+28),int(Word(t+56)),Byte(t+60),Value(t+64));
                Call(0xbf5400,{0,0,P(&node)});
            }
            Check(node==head);
        }
        U head=Word(0x18f43cc),node=Word(head);
        for (U k=0;k<Word(0x18f43d0);++k) {
            Check(node!=head);
            U p=start;
            while (p<end && Word(p)!=Word(node+8)) p+=4;
            Check(p!=end);
            std::printf(" +%u",(p-start)/4);
            node=Word(node);
        }
        Check(node==head && !vm.Top());
    }
};
} // namespace objective
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    Call(0x1066560);
    Call(0x10912d0);
    Call(0x10912e0);
    return objective::Run<objective::Original>(argc,argv);
}