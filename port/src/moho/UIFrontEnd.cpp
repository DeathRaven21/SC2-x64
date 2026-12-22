#include "UIFrontEnd.h"
#include "UISceneMovie.h"

namespace Moho {
UIFrontEnd::UIFrontEnd() {
    layer.kind=ui::Kind::Group;                                                // 0xb1c3d0
}
void UIFrontEnd::PauseMovie(bool value) {
    auto* control=background?background->Find("movie"):nullptr;
    if (control && movie) if (auto* playback=movie(*control)) playback->Pause(value);
}
} // namespace Moho
