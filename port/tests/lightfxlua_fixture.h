#pragma once
#include "gamelightfx_fixture.h"

namespace gamelightfx {
template<class VM> int Commands(int argc,char** argv) {
    VM vm;
    vm.Eval("saved_enable=LightFxEnable saved_start=LightFxStartSequence");
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        mode=(i/5)%7;
        vm.Default(i*0x8834112fu);
        vm.Eval("assert(saved_enable==LightFxEnable and saved_start==LightFxStartSequence)");
        constexpr const char* switches[]={"1","1.25","'1'","1.99","true","false","nil","0","2","-1",""};
        constexpr const char* choices[]={"'flash'","'gap'","'once'","'repeat_twice'",
                                          "'variable_list_of_items'","'not-found'","42","'empty'"};
        std::string code=std::string("assert(LightFxEnable(")+switches[i%11]+")==nil) "
            +"assert(LightFxStartSequence("+choices[(i/2)%8]+")==nil)";
        vm.Eval(code.c_str());
        vm.Dump(false);
        vm.Tick(0.5f);
        if (i%4==0) vm.Eval("LightFxStartSequence('repeat_twice')");
        if (i%6==0) vm.Eval("LightFxEnable(0)");
        vm.Tick(8);
        vm.Dump(false);
        std::puts("");
    }
    mode=0;
    vm.Eval("LightFxEnable(1) LightFxStartSequence('once') assert(calls>0)");
    vm.Tick(0);
    return 0;
}
} // namespace gamelightfx
