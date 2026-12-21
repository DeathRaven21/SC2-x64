#pragma once
#include "gsm_player.h"
#include "../gsmgame_fixture.h"

namespace gsmgame {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
using sti32::strings::Text;

inline void Register() {
    for (U f:{0xb5ea60,0x108ea30,0x108ea50}) Call(f);
    gsmplayer::Register();
    Call(0x108eaf0);
}
inline void Finish() {
    Call(0x10bed40);
    Call(0x10bed70);
    gsmplayer::Finish();
    Call(0x10bec80);
    Call(0x10bec20);
}
struct Record {
    U fields[0x1b8/4]{};
    Record() { Check(Call(0xa76d30,{},{P(this)})==P(this)); }
    Record(const Record& other) { Check(Call(0xa798a0,{0,0,0,0,0,P(&other)},{P(this)})==P(this)); }
    Record& operator=(const Record&)=delete;
    ~Record() { Call(0xa77ab0,{},{P(this)}); }
};
static_assert(sizeof(Record)==0x1b8);
struct PlayerPair {
    U key;
    gsmplayer::Record data;
};
static_assert(sizeof(PlayerPair)==0xa8);

inline void Transfer(U p,U i,bool checking) {
    Fields(i,[&](U offset,auto value,auto member) {
        (void)member;
        if constexpr (std::is_same_v<decltype(value),std::string>) {
            if (checking) Check(Text(p+offset)==value);
            else Call(0x405770,{0,p+offset},{P(value.data()),U(value.size())});
        } else {
            void* field=reinterpret_cast<void*>(p+offset);
            if (checking) Check(!std::memcmp(field,&value,sizeof(value)));
            else std::memcpy(field,&value,sizeof(value));
        }
    });
}
inline void Player(U p,U key,U index) {
    PlayerPair value{key,{}};
    gsmplayer::Transfer(P(&value.data),index,false);
    U out[2]{};
    Check(Call(0xadd560,{p+0x18,0,0,0,P(out)},{P(&value)})==P(out));
    Check(out[0] && (out[1]&255));
}
inline void Option(U p,const std::string& name) {
    U out[2]{};
    reftest::Text value;
    value.assign(name.data(),name.size());
    Call(0x7b04e0,{P(&value)},{p+0xc4,P(out)});
    Check(out[0]);
}
inline void Fill(U p,U i) {
    Transfer(p,i,false);
    for (auto entry:Entries(i)) Player(p,entry.first,entry.second);
    for (auto& name:Options(i)) {
        Option(p,name);
        Option(p,name);
    }
}
inline void VerifyPlayers(U p,const Players& expected) {
    Check(Word(p+0x20)==expected.size());
    U end=Word(p+0x1c),it=Word(end);
    for (auto& [key,index]:expected) {
        Check(it!=end && (Word(it+12)&255)==key);
        gsmplayer::Transfer(it+16,index,true);
        Call(0xa7c7d0,{0,0,P(&it)});
    }
    Check(it==end);
}
inline void Verify(U p,U i,bool existing=false) {
    Transfer(p,i,true);
    VerifyPlayers(p,Sorted(i,existing));
    auto options=Options(i);
    Check(Word(p+0xcc)==options.size());
    U end=Word(p+0xc8),it=Word(end);
    for (auto& name:options) {
        Check(it!=end && Text(it+12)==name);
        Call(0x7a87f0,{0,0,P(&it)});
    }
    Check(it==end);
}
inline void Runtime(U p,bool checking) {
    constexpr U words[]{0x2c,0x30,0x1a0,0x1b0};
    constexpr U bytes[]{0x10,0xd1,0x1b7};
    for (auto off:words) {
        U expected=off+0x41000000;
        if (checking) Check(Word(p+off)==expected);
        else Word(p+off)=expected;
    }
    for (auto off:bytes) {
        auto& field=*reinterpret_cast<unsigned char*>(p+off);
        if (checking) Check(field==1);
        else field=1;
    }
}
} // namespace gsmgame
