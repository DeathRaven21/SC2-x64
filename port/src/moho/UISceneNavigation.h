#pragma once
#include "UIScene.h"

namespace Moho::ui {
// The packed scene table and runtime type numbers differ. A filter of
// zero accepts all element types.
unsigned ControlType(Kind);
Element* Navigate(Element* from,unsigned filter,int dx,int dy,float degrees,
                  int anchor,bool preferRay);                                 // 0xb30740
void PlaceTooltip(Control& tip,const Control& anchor,const gpg::Rect2i& viewport,
                  bool below,int alignment);                                 // 0xb30b50
void SetVisibleByName(const std::vector<Element*>& elements,
                      const std::string& substring,bool visible);             // 0xb30c40
} // namespace Moho::ui
