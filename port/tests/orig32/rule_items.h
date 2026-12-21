#pragma once
#include "rule_bindings.h"

namespace bind32 {
// Each function frees the temporary std::string and restores inline storage.
inline void CheckKeyCleanup(std::initializer_list<unsigned> addresses) {
    for (unsigned a:addresses) for (auto key:{"x","a key longer than inline storage"}) {
        reftest::Text text;
        text.assign(key,std::strlen(key));
        Call(a,{0,0,0,0,P(&text)});
        Check(text.capacity==15 && !text.size && !text.small[0]);
    }
}
inline void CheckKeyAccess() {
    struct Node {
        U children[3]{};
        reftest::Text name;
    };
    for (auto key:{"","short","a key longer than inline storage"}) {
        Node entry;
        entry.name.assign(key,std::strlen(key));
        Check(Call(0x5d5f80,{P(&entry)+4})==P(reftest::Data(entry.name)));
        Check(Call(0x5d19c0,{0,0,0,0,P(&entry)})==P(&entry));
        Check(entry.name.capacity==15 && !entry.name.size && !entry.name.small[0]);
    }
}
struct Items : Session {
    using Session::Session;
    std::string Entries(U offset,U next) const {
        U header=Word(rules+offset+4),count=Word(rules+offset+8);
        std::string result=bpdata::U32(count);
        U node=Word(header);
        for (U i=0;i<count;++i) {
            Check(node!=header);
            auto* key=reinterpret_cast<const stats32::Text*>(node+12);
            auto* bp=reinterpret_cast<const Blueprint*>(Word(node+40));
            Check(bp && P(bp->spec)==rules);
            result+=bpdata::Text({key->c_str(),key->size})+bpdata::U32(bp->ordinal);
            Call(next,{0,0,P(&node)});
        }
        Check(node==header);
        return result;
    }
    std::string Catalog() const {
        U count=Call(0x5acc30,{0,rules});
        auto result=bpdata::U32(count);
        for (U i=0;i<count;++i) {
            auto obj=Call(0x5b6f60,{0,rules},{i});
            Check(obj && Word(obj+4)==rules);
            result+=Snapshot(obj);
        }
        return result+Global("__blueprints");
    }
};
} // namespace bind32
