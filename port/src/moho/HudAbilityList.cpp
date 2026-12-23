#include "HudAbilityList.h"
#include <algorithm>
#include <stdexcept>

namespace Moho::ui::command {
std::size_t NewCapacity(std::size_t size,std::size_t capacity) {
    if (size>=maxAbilities) throw std::length_error("vector<T> too long");     // 0xbcfa10
    if (size<capacity) return capacity;
    auto half=capacity/2;
    if (capacity>maxAbilities-half) return size+1;
    return std::max(size+1,capacity+half);
}

Abilities::iterator Insert(Abilities& entries,std::size_t position,const UnitAbilityInfo& source) {
    auto next=NewCapacity(entries.size(),entries.capacity());                  // 0xbcf6f0
    auto at=entries.begin()+position;
    // In particular, source can be a member of this very list. Copy it
    // before shifting a tail in place or disposing of the original storage.
    if (next>entries.capacity()) {
        Abilities copy;
        copy.reserve(next);
        copy.insert(copy.end(),entries.begin(),at);
        copy.push_back(source);
        copy.insert(copy.end(),at,entries.end());
        entries.swap(copy);
    } else {
        UnitAbilityInfo value(source);
        entries.insert(at,value);
    }
    return entries.begin()+position;
}
void Append(Abilities& entries,const UnitAbilityInfo& source) {
    if (entries.size()<entries.capacity()) entries.push_back(source);
    else Insert(entries,entries.size(),source);
}
Abilities::iterator Erase(Abilities& entries,std::size_t first,std::size_t last) {
    return entries.erase(entries.begin()+first,entries.begin()+last);
}
Ids::iterator Erase(Ids& entries,std::size_t i) {
    return entries.erase(entries.begin()+i);
}
std::size_t Find(const std::vector<std::string>& entries,const char* name) {
    if (!name) return entries.size();
    return std::find(entries.begin(),entries.end(),name)-entries.begin();
}
} // namespace Moho::ui::command
