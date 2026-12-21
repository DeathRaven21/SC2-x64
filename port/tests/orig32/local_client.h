#pragma once
#include "fresh_spawn.h"

namespace freshproduction {
struct LocalClient {
    U sim;
    clients::Host local{1,1,false};
    U send[2]{},decode[7]{},out=0;
    U beat=0;
    explicit LocalClient(U s) : sim(s) {
        Call(0x5ddf70,{0,local.m},{P("local"),0,42,0});
        Call(0x7f0970,{P(send),local.m});
        Call(0x7ee400,{P(decode),0,P(&out)},{sim,Word(sim+0x8cc),attached});
        Call(0x4a4330,{local.m+4},{0,31,P(decode)});
        Call(0x7f09a0,{0,P(send)},{0});
    }
    ~LocalClient() { Call(0x7ee440,{},{P(decode)}); }
    void Advance() {
        Call(0x7f2190,{0,P(send)},{1});
        Call(0x5df390,{0,local.m},{++beat});
        ++Word(sim+0x918);
    }
    void ShowState() const {
        using armycreate::Show;
        Show(Word(sim+0x920));
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        for (auto word:digest) Show(word);
    }
};
} // namespace freshproduction
