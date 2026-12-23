#pragma once
#include <iterator>
#include <list>
#include <stdexcept>
#include <string>

namespace Moho { class LuaObject; }

namespace Moho::ui::hover {
using Levels=std::list<int>;                                                  // 0xc1c3a0, 0xc1c3c0
inline void CheckGrowth(std::size_t count,std::size_t added) {                // 0xc1cc40
    constexpr unsigned limit=0x3fffffffu;
    if (count>limit || added>limit-count) throw std::length_error("list<T> too long");
}
inline void Insert(Levels& levels,Levels::const_iterator position,int value) { // 0xc1c790
    CheckGrowth(levels.size(),1);
    levels.insert(position,value);
}
inline auto Erase(Levels& levels,Levels::const_iterator position) {           // 0xc1cd70
    return position==levels.end()?levels.begin():levels.erase(position);
}
inline void Merge(Levels& dest,Levels& source) {                              // 0xc1c840
    if (&dest==&source) return;
    CheckGrowth(dest.size(),source.size());
    dest.merge(source);
}
inline void Splice(Levels& dest,Levels::const_iterator at,Levels& source,
                   Levels::const_iterator first,Levels::const_iterator last) { // 0xc1c8e0
    if (&dest!=&source) CheckGrowth(dest.size(),std::distance(first,last));
    dest.splice(at,source,first,last);
}

// A failed copy releases only nodes placed immediately before position.
// Retain source and destination iterators to the preexisting nodes.
template<class Iterator>
void Insert(Levels& levels,Levels::const_iterator position,Iterator first,Iterator last) {
    auto size=levels.size();                                                   // 0xc1cec0
    try {
        for (;first!=last;++first) Insert(levels,position,*first);
    } catch (...) {
        while (levels.size()>size) Erase(levels,std::prev(position));          // 0xc1cf2a
        throw;
    }
}

struct Rank { unsigned level=0,lower=0,upper=0; };
Rank Experience(const LuaObject& module,const std::string& type,unsigned points); // 0xc1c000
} // namespace Moho::ui::hover
