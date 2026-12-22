#pragma once
#include "world_snapshot.h"

namespace worldselect {
struct QueryHost : Input {
    using Input::Input;
    template<class Plan>
    void Begin(const Plan& p) {
        Word(0x18ca654)=P(ui.wrapper);
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        VerifyInput(!ui.Run("__blueprints={}"));
        U proto[5]{},missing[5]{};
        Call(0xabe310,{0,0,0,0,P(ui.wrapper),P(proto)});
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.data[0x1ac/4]=Call(0x5b6f60,{0,view.data[0x30/4]},{p.BP(j)});
            orders32::InitSnapshot(u);
            Call(0x4fb100,{},{u.Address()+0x1c8,P(proto),P(missing),P(missing),P(missing)});
            u.data[0x1c8/4]=0x13a0a44;
            blueprint32::Set(ui.Get(),u.data+0x1e8/4,j==0?"a":j==1?"b":"c");
        }
        blueprint32::Release(proto);
        Call(0x426690,{},{ui.Get(),U(ui.Top())});
    }
    void Script(const char* text) {
        if (ui.Run(text)) {
            std::fprintf(stderr,"%s\n",reinterpret_cast<char*>(Call(0x41b060,{},{ui.Get(),U(-1)})));
            std::abort();
        }
        VerifyInput(!ui.Top());
        std::puts(blueprint32::Result(ui).c_str());
    }
    void End() {
        for (auto& actor:units) {
            orders32::ReleaseSnapshot(actor);
            orders32::Detach(actor);
        }
        Word(0x18ca654)=0;
    }
};
} // namespace worldselect
