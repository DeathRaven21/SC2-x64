#pragma once
#include "strategy_item.h"

namespace strategy32::items {
inline U ptr,links;
inline void RegisterLinks() {
    Call(0x1084fb0);
    ptr=Call(0x950090);
    links=Lookup(0x1566760);
    Require(ptr && links);
}
inline void FinishLinks() {
    for (U f:{0x10b82a0,0x10b8270,0x10b8210,0x10b81e0}) Call(f);
}
struct Item {
    U words[25]{};
    U Addr() { return P(words); }
    Item() {
        U ref[2]{};
        Call(0x94ad10,{},{P(ref),Addr()});
        Require(ref[0]==Addr() && ref[1]==item);
    }
    ~Item() { Call(0x94ad70,{},{Addr()}); }
};
} // namespace strategy32::items
