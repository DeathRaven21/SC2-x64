#pragma once
#include "cmdactionser_fixture.h"

namespace attackerser {
using anires::Check;
using anires::U;
struct Sample {
    U n,mode,weapons,tasks,type,primary;
    explicit Sample(U index) : n(index),mode(n%8),weapons(n%5),tasks((n/5)%6),
        type((n/3)%3),primary(weapons&&n%7?n%weapons:~0u) {}
    bool Dynamic() const { return mode>=4; }
    bool ArmyFirst() const { return mode==5 || mode==7; }
    bool ListenerFirst() const { return mode==6 || mode==7; }
    bool HasUnit() const { return n%19!=0; }
    bool Driver() const { return n%11!=0; }
    bool HasWeapon(U i) const { return i<weapons && (n+i)%29; }
    bool HasTask(U i) const { return i<tasks && (n+i)%17; }
    bool Fire(U i) const { return (n+i)%13!=0; }
    bool Waiting(U i) const { return (n+i)%3==1; }
    bool Enabled() const { return n&8; }
    bool Melee() const { return n&16; }
    U Ticks(U i) const { return 3+(n+i)%23; }
    U Slot(U i) const { return weapons?i%weapons:~0u; }
    U Event() const { return (n/7)%4; }
    int Retry() const { return int(n%15)-4; }
    float Amount(U i) const { return float(n*9+i)*.125f; }
};
} // namespace attackerser
