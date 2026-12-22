#include "UIFrontEnd.h"
#include "UISceneMovie.h"

namespace Moho {
UIFrontEnd::UIFrontEnd() {
    layer.kind=ui::Kind::Group;                                                // 0xb1c3d0
}
void UIFrontEnd::ShowRings(bool value) {
    if (auto* group=rings?rings->Find("g_rings"):nullptr) group->SetVisible(value);
}
void UIFrontEnd::PauseMovie(bool value) {
    auto* control=background?background->Find("movie"):nullptr;
    if (control && movie) if (auto* playback=movie(*control)) playback->Pause(value);
}
} // namespace Moho
