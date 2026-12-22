#pragma once
#include "script_state.h"
#include "bvser.h"
#include "taskcounts.h"
#include "statvalues.h"
#include "../maui_host.h"

namespace maui32 {
using mauitest::U;
using mauitest::Check;
using bvser32::Word;
using bvser32::Slot;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

inline void Prepare(bool bindings=false) {
    taskcounts32::Prepare();
    bvser32::Redirect();
    stats32::PrepareValues(true);
    for (U fn:{0xb5ec70u,0xb5edb0u,0x1066240u,0x10662a0u,0x10662b0u}) Call(fn);
    Call(0x1085ee0);
    Call(0x1085ec0);
    Call(0x1085c40);
    Call(0x1085c60);
    if (bindings) {
        Call(0x9809e0);
        Call(0x1085c80);
        for (U fn=0x1085ca0;fn<=0x1085eb0;fn+=16) Call(fn);
    }
    Call(0xb5d550);
    for (U fn:{0x10863d0,0x10863f0,0x1086410}) Call(fn);
}
inline void Finish() {
    for (U fn:{0x10b95f0,0x10b95e0,0x10b95d0,0x10b93f0,0x10b93e0,
               0x109bca0,0x109bc40,0x109bbb0}) Call(fn);
}

struct State {
    script32::State vm;
    State() { Run(mauitest::intro); }
    void Bind() {
        for (U form=Word(0x1528298);form;form=Word(form+16))
            Call(Slot(form,0),{0,form},{P(vm.wrapper)});
    }
    void Run(const char* code) {
        int previous=vm.Top();
        if (vm.Run(code)) {
            auto* message=reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)}));
            std::fprintf(stderr,"%s -> %s\n",code,message?message:"error");
            std::abort();
        }
        Check(previous==vm.Top());
    }
    void Global(U* out,const char* name) {
        Call(0x46f8c0,{},{vm.Get(),P(name)});
        Call(0x46f450,{0,P(out)},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
    }
    void Release(U* obj) { Call(0x422870,{0,P(obj)}); }
    std::string Result() {
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::string s=reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)}));
        Call(0x426690,{},{vm.Get(),1});
        return s;
    }
    void Construct(U p,const char* table,U parent=0,const char* name="") {
        U value[5]{},text[7]{};
        Check(std::strlen(name)<=15);
        std::memcpy(text+1,name,std::strlen(name));
        Global(value,table);
        Check(Call(0x983490,{},{p,P(value),parent,0,text[1],text[2],text[3],text[4],
                                 U(std::strlen(name)),15})==p);
        Release(value);
    }
    // The frame owns a pending-destruction list following the base control.
    // Supply storage for both links in the fixture object.
    void Root(U p) {
        Word(p+0x100)=p;
        Word(p+0x138)=Word(p+0x13c)=p+0x138;
    }
    void Delete(U p,bool allocated=false) { Call(Slot(p,2),{0,p},{U(allocated)}); }
};
} // namespace maui32
