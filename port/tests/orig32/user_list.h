#pragma once
#include "user_selection.h"
#include "taskcounts.h"
#include "spatial_entities.h"
#include "../userlist_fixture.h"

namespace userlist {
using bvser32::Word;
using clients::Byte;
inline void Prepare(std::initializer_list<U> binders) {
    bvser32::Redirect();
    taskcounts32::Prepare();
    spatial32::Prepare();
    clients::Init();
    orders32::RegisterUserUnit(true);
    Call(0xb661b0);
    Call(0x1066560);
    for (U entry:binders) Call(entry);
}

struct Original {
    struct Manager {
        U* vt;
        U slots[18]{};
        Manager() : vt(slots) { slots[17]=P(reinterpret_cast<void*>(&Emit)); }
        static void __thiscall Emit(Manager*,U* message) {
            Wire(reinterpret_cast<const char*>(message[0]),message[1]-message[0]);
        }
    } manager;
    U send[2]{};
    local32::Driver driver{P(send),1};
    usercmd32::Database db{0};
    orders32::Unit units[3];
    unitmap32::DB<3> entities;
    orders32::View view{db,driver};
    script32::State ui;
    Original() {
        Call(0x7f0970,{P(send),P(&manager)});
        view.data[0x60/4]=P(entities.head);
        view.data[0x64/4]=3;
        view.data[0x28/4]=P(ui.wrapper);
        Word(0x18ca654)=P(ui.wrapper);
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        Check(!ui.Run(init));
        for (U j=0;j<3;++j) {
            auto& unit=units[j];
            unit.Init(12+j);
            unit.data[0xc/4]=view.Address();
            entities.nodes[j].key=12+j;
            entities.nodes[j].value=unit.Address();
            orders32::Attach(ui,unit,j==0?"a":j==1?"b":"c");
        }
        if (ui.Top()) Call(0x426690,{},{ui.Get(),U(ui.Top())});
    }
    ~Original() {
        for (auto& unit:units) orders32::Detach(unit);
        Word(0x18ca654)=0;
    }
    void Beat(U beat) { driver.Set(beat,0,1); }
    void Session(bool active) { Word(0x18f0698)=active ? driver.Address() : 0; }
    void Submit(const char* script) {
        blueprint32::Run(ui,script);
        std::printf("%s ",blueprint32::Result(ui).c_str());
    }
};
} // namespace userlist
