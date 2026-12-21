#pragma once
#include "rules_runtime.h"
#include "../blueprint_vm.h"

namespace bind32 {
using namespace runtime32;
inline int __cdecl Format(char* out,size_t n,size_t limit,const char* format,va_list args) {
    return _vsnprintf_s(out,n,limit,format,args);
}
inline void Install(std::initializer_list<unsigned> entries) {
    runtime32::Install();
    HookJump(0xf0e45a,reinterpret_cast<void*>(Format));
    for (unsigned i:entries) {
        Call(0x106a160+16*i);
        auto a=Word(0x1528288);
        auto name=reinterpret_cast<char*>(Word(a+4));
        auto help=reinterpret_cast<char*>(Word(a+12));
        std::printf("%s/%s\n",name,help);
    }
}

struct Session {
    U rules;
    explicit Session(const std::string& source,bool spew=false,const std::string& mods={}) {
        static const char* args[]{"fixture","/spewbp"};
        Word(0x16875a0)=spew ? 2 : 1;
        Word(0x16875a4)=P(args);
        rules=Make(source,mods);
    }
    Session(const Session&)=delete;
    ~Session() { runtime32::Drop(rules); }
    void Exec(const std::string& code) {
        Current()=rules;
        runtime32::Run(rules,code);
        Current()=0;
    }
    std::string Snapshot(U obj) const {
        U value[5]{},ref[2]{};
        Call(Slot(obj,1),{0,obj},{P(ref)});
        Check(ref[0]==obj && ref[1]);
        Call(0x5041b0,{},{P(value),P(ref),Wrapper(rules)});
        Call(0x4267e0,{0,P(value)});
        auto result=bpdata::Export(State(rules),-1);
        Call(0x426690,{},{State(rules),1});
        Release(value);
        return result;
    }
    std::string Global(const char* name) const {
        auto L=State(rules);
        Call(0x46f8c0,{},{L,P(name)});
        auto result=bpdata::Export(L,-1);
        Call(0x426690,{},{L,1});
        return result;
    }
};
} // namespace bind32
