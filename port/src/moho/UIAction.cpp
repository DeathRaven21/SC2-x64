#include "UIAction.h"
#include "GridLine.h"
#include "SerializedEnum.h"

namespace Moho {
void UI_RegisterActionType() {
    // The prefix ends before the underscore. Names returned by GetLexical
    // retain that separator.
    static constexpr gpg::REnumValue actions[]{                                // 0xa21770
        {EUIAT_None,"EUIAT_None"},
        {EUIAT_Command,"EUIAT_Command"},
        {EUIAT_Build,"EUIAT_Build"},
        {EUIAT_BuildAnchored,"EUIAT_BuildAnchored"},
        {EUIAT_Select,"EUIAT_Select"},
        {EUIAT_EditGraphDrag,"EUIAT_EditGraphDrag"},
        {EUIAT_Cancel,"EUIAT_Cancel"}
    };
    static detail::SerializedEnumInfo type(typeid(EUIActionType),"EUIActionType",
        ".?AW4EUIActionType@Moho@@","EUIAT",actions,sizeof actions/sizeof *actions);
}

Vector2i RoundUIPoint(Vector2f point) {
    return {RoundToInt(point.x),RoundToInt(point.y)};
}
} // namespace Moho
