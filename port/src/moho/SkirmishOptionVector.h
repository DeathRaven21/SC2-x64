#pragma once
#include "SimVectorInsert.h"
#include "SkirmishMenu.h"
#include <algorithm>

namespace Moho::skirmish {
using Choices=std::vector<SkirmishSetup::Choice>;
using Options=std::vector<SkirmishMenu::Option>;
inline auto InsertChoice(Choices& rows,std::size_t index,const SkirmishSetup::Choice& value) {
    return SimVectorInsert<0x54>(rows,index,value);                            // 0xc81ea0,0xc82980
}
inline auto InsertOption(Options& rows,std::size_t index,const SkirmishMenu::Option& value) {
    return SimVectorInsert<0xa8>(rows,index,value);                            // 0xc82030,0xc82d70
}
inline auto EraseOptions(Options& rows,std::size_t first,std::size_t last) {   // 0xc820a0
    if (first!=last) {
        auto end=std::copy(rows.begin()+last,rows.end(),rows.begin()+first);
        rows.erase(end,rows.end());
    }
    return rows.begin()+first;
}
} // namespace Moho::skirmish
