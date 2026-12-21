#pragma once
#include "entityser_fixture.h"

namespace entityser {
struct Contact {
    U i;
    bool Database() const { return i%4<2; }
    bool Source() const { return Database() && i%8!=0; }
    U Count() const { return Source()?1+(i/4)%4:1; }
    U Prefix() const { return i%2 ? 0x100000u:0x10000000u; }
    U Id(U j) const { return 0x30100000u+j; }
    U Armies(U j) const { return (i+j)%7; }
    bool Flag(U j,U k) const { return ((i*13+j*17)>>k)&1; }
    U Key(U j,U k) const { return i*71+j*277+k; }
    static U Mask(U key) { return 0x8576131du*key; }
    static bool Visible(U key) { return key%3!=0; }
    static bool Dead(U key) { return key%5==0; }
};
} // namespace entityser
