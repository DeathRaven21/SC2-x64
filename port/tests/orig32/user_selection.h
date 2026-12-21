#pragma once
#include "user_order.h"
#include "script_state.h"

namespace orders32 {
inline void RegisterUserUnit(bool bases) {
    if (bases) for (U f:{0xb5edb0,0x1066240,0x10662b0,0x5e4070}) Call(f);
    Call(0x108e250);
}
inline void RegisterUserForms() {
    for (U f:{0x1066560,0xa40590,0xa407d0,0xa40ae0,0xab27a0,0xab2a60}) Call(f);
}
inline void Attach(script32::State& vm,Unit& unit,const char* name) {
    U object=unit.Address()+0x1c8;
    Call(0x4fb060,{},{object});
    Word(object)=0x13a0a44;
    U table[5]{};
    blueprint32::Get(P(vm.wrapper),table,name);
    Call(0x4fb3a0,{P(table),object});
    blueprint32::Release(table);
}
inline void Detach(Unit& unit) {
    Call(0x4fb400,{},{unit.Address()+0x1c8});
}
struct SelectionView : View {
    U ids;
    SelectionView(usercmd32::Database& db,local32::Driver& driver)
        : View(db,driver),ids(driver.Address()+0xe8) {
        data[0]=data[1]=Address();
        Call(0x9c5d40,{0,0,0,0,Address()+0x4cc});
        Call(0x402ec0,{0,ids});
    }
    ~SelectionView() {
        Call(0x402df0,{0,ids});
        U out[2]{},head=data[0x4d0/4];
        Call(0x9c7590,{0,0,0,0,Address()+0x4cc,P(out)},{Word(head),head});
        Call(0xbbc8a0,{},{head});
    }
    bool Selected(U id) { return Call(0x4045a0,{0,id,ids})!=0; }
};
} // namespace orders32
