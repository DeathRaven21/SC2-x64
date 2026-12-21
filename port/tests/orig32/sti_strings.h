#pragma once
#include "bvser.h"
#include "ref_view.h"
#include "../stistrings_fixture.h"

namespace sti32 {
namespace strings {
using namespace stistr;
using bvser32::Slot;
using bvser32::Word;
struct Shared { U ptr,control; };
struct RawMap { U proxy,head,count; };
static_assert(sizeof(RawMap)==12);

inline U Register() {
    Call(0x106b780);
    U t=bvser32::Lookup(0x153db40);
    Check(t==0x1938b70 && Word(t+8)==12 && Word(t+12)==1);
    Check(Call(0x60a940)==t && Word(t+28)==0x60b460 && Word(t+20)==0x60b5f0);
    return t;
}

inline void Enable(U t) {
    Call(0x60a920,{t});
    Check(Word(t+0x48)==0x60bc60 && Word(t+0x54)==0x60bd40);
    Check(Word(t+0x50)==0x60bd00 && Word(t+0x5c)==0x60bdc0);
}
inline void Finish() {
    Call(0x10a37a0);
    Call(0x10a3890);
    Check(Word(0x1938b70)==0x131f4a4);
}
inline void Init(RawMap& m,U i) {
    constexpr U f[]{0x60c860,0x60cd40,0x60d090};
    Call(f[i%3],{0,0,0,0,P(&m)});
    Check(m.head && !m.count && Word(m.head)==m.head);
}
inline void Drop(RawMap& m,U i) {
    constexpr U f[]{0x60c030,0x60c8d0,0x60cee0,0x60bfe0};
    Call(f[i%4],{P(&m)},{0});
    Check(!m.head && !m.count);
}
inline void Insert(RawMap& m,const Pair& entry,bool success) {
    reftest::Text key,value;
    key.assign(entry.first.data(),entry.first.size());
    value.assign(entry.second.data(),entry.second.size());
    U pair[14]{},result[2]{};
    Check(Call(0x60bf40,{},{P(pair),P(&key),P(&value)})==P(pair));
    Check(Call(0x60be10,{},{P(&m),P(result),P(pair)})==P(result));
    Check(result[0] && (result[1]&255)==success);
    Call(0x60b780,{0,0,0,0,P(pair)});
}
inline std::string Text(U p) {
    auto& s=*reinterpret_cast<reftest::Text*>(p);
    return std::string(reftest::Data(s),s.size);
}
inline void Verify(const RawMap& m,const Map& expected) {
    Check(m.count==expected.size() && Call(0x60b750,{P(&m)})==m.count);
    U p=0,end=0;
    Call(0x60bdf0,{P(&p),P(&m)});
    Call(0x60be00,{P(&end),P(&m)});
    Check(end==m.head && p==Word(end));
    auto it=expected.begin();
    for (U k=0;k<m.count;++k,++it) {
        Check(Call(0x60bfd0,{P(&p),0,P(&end)})==1);
        U pair=Call(0x60bfb0,{P(&p)});
        Check(pair==p+12 && Text(pair)==it->first && Text(pair+28)==it->second);
        U previous=0;
        if (k%2) Call(0x60bfc0,{0,0,0,0,P(&p)});
        else Call(0x60d590,{0,0,P(&p),0,P(&previous)});
    }
    Check(p==end && it==expected.end());
    while (it!=expected.begin()) {
        --it;
        Call(0x60cba0,{0,0,0,0,P(&p)});
        Check(Text(p+12)==it->first);
    }
}
inline void Fill(RawMap& m,U i) {
    Map expected;
    for (const auto& entry:Inputs(i)) Insert(m,entry,expected.insert(entry).second);
    Verify(m,expected);
}
inline void Release(Shared& r) { Call(0x611440,{P(&r)}); }
} // namespace strings
} // namespace sti32
