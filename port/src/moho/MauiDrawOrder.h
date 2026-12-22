#pragma once
#include <cstddef>
#include <vector>

namespace Moho {
class CMauiControl;

namespace maui_order {
using Controls=std::vector<CMauiControl*>;
void Insert(Controls&,std::size_t position,CMauiControl*);                      // 0x988410
void Sort(Controls&);                                                          // 0x9894d0
void Sort(Controls&,CMauiControl** scratch,std::size_t available);              // 0x989d20
}
} // namespace Moho
