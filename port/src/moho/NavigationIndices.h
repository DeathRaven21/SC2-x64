#pragma once
#include <algorithm>
#include <vector>

namespace Moho {
namespace nav {
using Indices=std::vector<unsigned>;

// 0xb4a190 reserves exactly the request. 0xb4a310 appends space using
// the current *size* for the extra half, even if it is below capacity.
inline void Reserve(Indices& list,std::size_t count) {
    if (count>list.capacity()) list.reserve(count);
}
inline void Resize(Indices& list,std::size_t count) {                          // 0xb4a1c0
    if (count>list.capacity()) list.reserve(std::max(count,list.size()+list.size()/2));
    list.resize(count);
}
inline void Push(Indices& list,unsigned i) {                                  // 0xb4a280
    Resize(list,list.size()+1);
    list.back()=i;
}
inline void ReplaceTail(Indices& list,unsigned kept,const Indices& tail) {
    Resize(list,kept+tail.size());
    std::copy(tail.begin(),tail.end(),list.begin()+kept);
}
} // namespace nav
} // namespace Moho
