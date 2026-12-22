#pragma once
#include "gsmtrees_fixture.h"
#include <cstdint>
#include <string>

namespace gsmtrees {
using Lobby=std::uint64_t;
struct ListingKey {
    std::string name,text;
    U number,comparison,kind;
    Lobby lobby;
    ListingKey(Trial t,U n)
        :name("key"+std::to_string(t.Key(n))),number(Bits(t.i,n)),comparison(~n),
         kind((t.i+n)%3),lobby((Lobby(t.i%3?t.Key(n):0xffffffffu)<<32)|t.Key(n)) {
        if (!kind) text.assign(n%4?4+n:0,char('A'+n%26));
    }
};
inline void ShowFilter(const char* name,const char* text,U number,U comparison,U kind) {
    std::printf(" %s=%s.%x.%x.%u",name,text?text:"",number,comparison,kind);
}
inline void ShowLobby(Lobby value) {
    std::printf(" %llx",static_cast<unsigned long long>(value));
}
template<class Trees> void Exercise(Trees& host,Trial t) {
    for (U n:t.Order()) {
        ListingKey key(t,n);
        host.Insert(key,true);
        key.text="duplicate";
        host.Insert(key,false);
    }
    U size=t.Count();
    host.Show(size);
    if (size) {
        U index=t.i%3==0?0:t.i%3==1?size-1:size/2;
        host.Erase(index,index+1,true);
        host.Show(--size);
    }
    U first=size/4,last=size-size/4;
    host.Erase(first,last,false);
    size-=last-first;
    host.Show(size);
    for (U i=0;size;++i) {
        U index=Bits(t.i,i)%size;
        host.Erase(index,index+1,true);
        --size;
    }
    host.Show(0);
}
} // namespace gsmtrees
