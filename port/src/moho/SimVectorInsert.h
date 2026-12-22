#pragma once
#include "SimVectorCount.h"
#include <algorithm>
#include <vector>

namespace Moho {
// Insert one record using the x86 slot width and growth limit. Copying
// into fresh storage gives nested vectors the capacity of their size.
// Assignment into an existing record may retain a larger allocation.
template<std::size_t width,class T>
auto SimVectorInsert(std::vector<T>& rows,std::size_t index,const T& value) {
    if (index>rows.size()) throw std::out_of_range("vector insert position");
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
} // namespace Moho
