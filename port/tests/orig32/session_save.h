#pragma once
#include "bvser.h"
#include "ref_view.h"
#include "../sessionser_fixture.h"

namespace sessionser {
using bvser32::Lookup;
using bvser32::Word;
using bvser32::Slot;

struct Shared { U ptr=0,control=0; };
inline void Release(Shared& p) { Call(0xa7deb0,{P(&p)}); }
struct Record {
    U proxy=0,head=0,count=0;
    bool version2=false;
};
static_assert(sizeof(Record)==16);

inline void Register() {
    bvser32::Redirect();
    for (U f:{0xb5ea60,0x106b3a0,0x106b3c0,0x108d660,0x108d680,0x108d8a0}) Call(f);
    Call(0xb661b0);
}
inline void Finish() {
    for (U f:{0x10be3f0,0x10be420,0x10be330,0x10be2d0,0x10a3340,0x10a32e0}) Call(f);
}
inline void Insert(Record& m,const Pair& entry) {
    struct Item { U id; reftest::Text text; } item{};
    item.id=entry.first;
    item.text.assign(entry.second.data(),entry.second.size());
    U result[2]{};
    Check(Call(0xa906d0,{P(&m)},{P(result),P(&item)})==P(result));
    Check(result[0] && (result[1]&255));
}
inline void Verify(const Record& m,const Values& expected) {
    Check(m.head && m.count==expected.size());
    U p=Word(m.head);
    for (auto& [id,text]:expected) {
        Check(p!=m.head && Word(p+12)==id);
        const auto& value=*reinterpret_cast<reftest::Text*>(p+16);
        Check(std::string(reftest::Data(value),value.size)==text);
        Call(0xa911c0,{0,0,P(&p)});
    }
    Check(p==m.head);
}
} // namespace sessionser
