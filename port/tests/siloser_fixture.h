#pragma once
#include "cmdactionser_fixture.h"

namespace siloser {
using cmdactionser::U;
using cmdactionser::Check;
using cmdactionser::Cases;
inline U Mode(U n) { return n%3; }
inline U Count(U n) { return n%9==2?43:n%9; }
inline int Slot(U n,U k) { return int((n+7*k)%5)-1; }
inline U Owner(U n,U k) { return (n>>(2*k))%3; }
inline int Ammo(U n,U k) { return int((n+3*k)*0x708a3c67u); }
inline U Increment(U n) {
    constexpr U special[]={0x7f800001,0xff800001,0x7fc00004,0xff800000,0x80000000,1,0,0x3dcccccd};
    return n&8 ? n*0x6325fe3 : special[n%8];
}
inline U Stored(U n) {
    U bits=Increment(n);
    return (bits&0x7fffffff)>0x7f800000 ? bits|0x400000 : bits;
}
} // namespace siloser
