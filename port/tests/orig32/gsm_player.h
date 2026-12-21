#pragma once
#include "sti_strings.h"
#include "../gsmplayer_fixture.h"
#include <type_traits>

namespace gsmplayer {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;

inline void Register() {
    Call(0x108ea90);
    Call(0x108eab0);
}
inline void Finish() {
    Call(0x10bed10);
    Call(0x10becb0);
}

struct Record {
    U fields[41]{};
    Record() { Check(Call(0xa99820,{},{P(this)})==P(this)); }
    Record(const Record& other) { Check(Call(0xa7c5b0,{0,P(&other)},{P(this)})==P(this)); }
    Record& operator=(const Record&)=delete;
    ~Record() { Call(0xa7c6f0,{},{P(this)}); }
};

inline void Transfer(U p,U i,bool checking) {
    Fields(i,[&](U offset,auto value,auto) {
        if constexpr (std::is_same_v<decltype(value),std::string>) {
            if (checking) Check(sti32::strings::Text(p+offset)==value);
            else Call(0x405770,{0,p+offset},{P(value.data()),U(value.size())});
        } else {
            void* field=reinterpret_cast<void*>(p+offset);
            if (checking) Check(!std::memcmp(field,&value,sizeof(value)));
            else std::memcpy(field,&value,sizeof(value));
        }
    });
}
inline void Runtime(U p,bool checking) {
    auto& map=*reinterpret_cast<sti32::strings::RawMap*>(p+0x94);
    if (checking) {
        Check(Word(p+8)==1 && Word(p+0x3c)==1);
        sti32::strings::Verify(map,{{"local","transient"}});
    } else {
        Word(p+8)=Word(p+0x3c)=1;
        sti32::strings::Insert(map,{"local","transient"},true);
    }
}
} // namespace gsmplayer
