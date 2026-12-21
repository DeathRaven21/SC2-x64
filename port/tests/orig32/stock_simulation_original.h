#pragma once
#include "kore_runtime.h"
#include "../stock_simulation.h"

namespace stocksim {
using namespace bind32;
inline void Initialize() {
    RegisterArchive();
    for (U entry:{0x107fdf0,0x106f500,0x10783e0,0x10654f0,0x1065550,0x1065560,
                  0x1065580,0x1065590,0x10655c0,0x1066630,
                  0x41f9b0,0x41fc40,0x4a19e0,0x4a1ae0,
                  0x108eef0,0x108ef00,0x108ef10,0x108ef20,
                  0x1080070,0x1080360,0x1080370,0x1098040,0x1098070,0x1098090,
                  0x10980b0,0x10980d0,0x10980f0,0x1098110,0x1098220,0x544800}) Call(entry);
    for (U i=0;i<30;++i) Call(0x1066650+16*i);
    for (U i=0;i<4;++i) Call(0x1068050+16*i);
    for (auto group:{"models","anims","d3d_textures"})
        Call(0x4d15c0,{0,0,P(group)},{Lookup(0x152dacc)});
}
inline void Original(U rules) {
    script32::State vm;
    U L=vm.Get(),wrapper=P(vm.wrapper);
    for (U init:{0xee8360,0xee65d0,0xee5640}) Check(!Call(init,{},{L}));
    for (U group:{0x1528284,0x1529338}) {
        Call(0x500e80,{group,0,0,0,0,wrapper});
        Call(0x41aed0,{},{L,0});
    }
    Call(0x5b4d60,{0,rules},{wrapper});
    blueprint32::Run(vm,"debug.debug=nil __language='us' "
        "package={} os={} io={stdin={},stdout={},stderr={}} collectgarbage('stop')");
    blueprint32::Run(vm,"doscript('/lua/simInit.lua')");
    blueprint32::Run(vm,"doscript('/lua/system/saveload.lua')");
    blueprint32::Run(vm,Validate);
    blueprint32::Run(vm,RoundTrip);
    auto& ui=*reinterpret_cast<stats32::Text*>(0x18f250c);
    Check(!std::strcmp(ui.c_str(),"us") && !Word(0x18f2500));
    for (auto* key:{"simSummary","simTables"}) {
        Call(0x46f8c0,{},{L,P(key)});
        bptest::Print(bpdata::Export(L,-1),true);
        Call(0x426690,{},{L,1});
    }
    Call(0x5b5a00,{0,rules},{wrapper});
}
}
