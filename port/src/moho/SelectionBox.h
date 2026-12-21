#pragma once

namespace Moho {
struct IGlyphRenderer;
class SelectionDragger2D;

inline unsigned DragSelectColor=0x80000000u;                                  // 0x151def0
void DrawSelectionBox(IGlyphRenderer&,const SelectionDragger2D&);              // 0xc100f0
} // namespace Moho
