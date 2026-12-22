#pragma once
#include "SimVectorCount.h"
#include "SkirmishMenu.h"
#include <algorithm>

namespace Moho::skirmish {
namespace detail {
// The two original vectors share an insertion algorithm, with different
// x86 record widths. Copy construction gives each nested list its live
// size as capacity. Assignment into an existing row can reuse its space.
template<std::size_t width,class T>
auto InsertRecord(std::vector<T>& rows,std::size_t index,const T& value) {
    if (rows.size()==rows.capacity()) {
        std::vector<T> next;
        next.reserve(SimVectorAppendCapacity<width>(rows.size()));
        auto split=rows.begin()+index;
        next.insert(next.end(),rows.begin(),split);
        next.push_back(value);
        next.insert(next.end(),split,rows.end());
        rows.swap(next);
    } else if (index==rows.size()) {
        rows.push_back(value);
    } else {
        // The source can be a row about to be overwritten.
        T saved=value;
        rows.push_back(rows.back());
        std::copy_backward(rows.begin()+index,rows.end()-2,rows.end()-1);
        rows[index]=saved;
    }
    return rows.begin()+index;
}
} // namespace detail

using Choices=std::vector<SkirmishSetup::Choice>;
using Options=std::vector<SkirmishMenu::Option>;
inline auto InsertChoice(Choices& rows,std::size_t index,const SkirmishSetup::Choice& value) {
    return detail::InsertRecord<0x54>(rows,index,value);                       // 0xc81ea0,0xc82980
}
inline auto InsertOption(Options& rows,std::size_t index,const SkirmishMenu::Option& value) {
    return detail::InsertRecord<0xa8>(rows,index,value);                       // 0xc82030,0xc82d70
}
inline auto EraseOptions(Options& rows,std::size_t first,std::size_t last) {   // 0xc820a0
    if (first!=last) {
        auto end=std::copy(rows.begin()+last,rows.end(),rows.begin()+first);
        rows.erase(end,rows.end());
    }
    return rows.begin()+first;
}
} // namespace Moho::skirmish
