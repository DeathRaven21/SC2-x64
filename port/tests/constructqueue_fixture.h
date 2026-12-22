#pragma once
#include "constructionbar_fixture.h"

namespace worldselect {
struct QueuePlan {
    U seed;
    U Row() const { return seed%13; }
    U Target() const { return 3+(seed/7)%5; }
    U Clicked() const { return seed%29 ? Target()+100 : 999; }
    U Size() const { return seed%31 ? Target()+1+seed%4 : 0; }
    U Code() const { return seed%13 ? (seed%3 ? 3 : 1) : 2; }
    U Mods() const { return seed/5%4 | ((seed/11%2)<<9); }
    bool Alternate() const { return (seed/2)%2; }
    bool Current() const { return seed%19!=0; }
    bool HasIcon() const { return seed%23!=0; }
    U Blueprint(U i) const {
        U item=seed/13%8;
        if (i>Target() || i+3<Target()) return item+1;
        if (i+1==Target() && seed%5==0) return item+1;
        return item;
    }
    U Type(U i) const {
        if ((i==Target() && seed%17==0) || (i+1==Target() && seed%7==0)) return 2;
        return 9+(i&1);
    }
    U Amount(U i) const { return ((seed/3)+i*3)%11; }
    std::string Icon() const { return "buildqueue_uniticon"+std::to_string(Row()+1); }
};
} // namespace worldselect
