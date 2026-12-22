#pragma once
#include "MathReflect.h"

namespace Moho {
// The event dispatcher also accepts value 6 internally. The reflected list
// skips it, leaving Cancel at the original value.
enum EUIActionType : int {
    EUIAT_None=0,EUIAT_Command=1,EUIAT_Build=2,EUIAT_BuildAnchored=3,
    EUIAT_Select=4,EUIAT_EditGraphDrag=5,EUIAT_Cancel=7
};
void UI_RegisterActionType();                                                  // 0x108a120, 0xa216b0
Vector2i RoundUIPoint(Vector2f point);                                         // 0xa21af0
} // namespace Moho
