#pragma once
#include <map>
#include <stdexcept>

namespace Moho {
class UserUnit;
class CMauiFloatText;
namespace draw {
// Borrowed references only. The frame owns the text controls and the session
// owns the unit. The key is the unit itself, including on the 64-bit build.
struct EconomyTextEntry {
    float duration=0,elapsed=0;
    UserUnit* unit=nullptr;
    CMauiFloatText* label=nullptr;
};
class EconomyTextCache {
public:
    using Map=std::map<UserUnit*,EconomyTextEntry>;
    using iterator=Map::iterator;
    Map entries;                                                             // 0x18efec8

    static void CheckSize(std::size_t n) {
        if (n>=0x0ccccccbu) throw std::length_error("map/set<T> too long");    // 0xa5c8b0
    }
    iterator Insert(iterator hint,const Map::value_type& pair) {             // 0xa5c0c0
        if (entries.size()>=0x0ccccccbu) {
            auto it=Find(pair.first);
            if (it!=entries.end()) return it;
            CheckSize(entries.size());
        }
        return entries.insert(hint,pair);
    }
    EconomyTextEntry& Get(UserUnit* key) {                                   // 0xa5be70
        auto it=entries.lower_bound(key);
        if (it==entries.end() || it->first!=key) it=Insert(it,{key,{}});
        return it->second;
    }
    iterator Find(UserUnit* key) { return entries.find(key); }               // 0xa5bfd0
    std::size_t Erase(UserUnit* key) { return entries.erase(key); }           // 0xa5bf40
    iterator Erase(iterator it) {                                            // 0xa5c540
        if (it==entries.end()) throw std::out_of_range("invalid map/set<T> iterator");
        return entries.erase(it);
    }
    iterator Erase(iterator first,iterator last) { return entries.erase(first,last); } // 0xa5c1e0
    void Clear() { entries.clear(); }                                        // 0xa5bf90
};
} // namespace draw
} // namespace Moho
