#include "blueprint.h"
#include "../uimessage_fixture.h"

namespace uimessage {
using bvser32::Word;
static void Catch(U ptr,U thunk,U target) {
    U info=Word(Word(ptr)+1);
    Check(Word(info)==0x19930522 && Word(info+12)==1);
    U block=Word(info+16),entry=Word(block+16);
    Check(Word(block+12)==1 && Word(entry+12)==thunk);
    Check(!std::strcmp(reinterpret_cast<const char*>(Word(entry+4)+8),".?AVruntime_error@std@@"));
    Check(Call(thunk)==target);
}
struct Original {
    script32::State vm;
    U user[0x210/4]{},bp[0x60/4]{},controller[13]{};
    Original() {
        // No x86 MSVC unwinder. Verify the catch targets, then exercise
        // protected error paths separately in the native fixture.
        Catch(0xa3d9fb,0xa3dbd9,0xa3dbc5);
        Catch(0xa3dec6,0xa3e08d,0xa3e093);
        Word(0x18ca5d0)=P(controller);
        controller[12]=P(vm.wrapper);
        blueprint32::Run(vm,script);
        user[0x1c0/4]=0x13a09e4;
        blueprint32::Get(P(vm.wrapper),user+0x1e8/4,"unit");
        bp[0x5c/4]=7;
    }
    ~Original() {
        blueprint32::Release(user+0x1e8/4);
        Word(0x18ca5d0)=0;
    }
    void Begin(Trial t) { blueprint32::Run(vm,t.Begin()); }
    void Receive(const char* name,const std::string& data) {
        U mem[]={P(data.data()),0,P(data.data()),P(data.data()+data.size())};
        Call(0xa3d9f0,{0,P(mem)},{P(name)});
        Check(!vm.Top());
    }
    bool Detect() {
        bool result=Call(0xa3dec0,{},{P(user),P(bp)})&255;
        Check(!vm.Top());
        return result;
    }
    std::string Result() { return blueprint32::Result(vm); }
};
} // namespace uimessage
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return uimessage::Cases<uimessage::Original>(argc,argv);
}