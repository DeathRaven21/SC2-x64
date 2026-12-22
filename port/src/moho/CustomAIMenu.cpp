#include "CustomAIMenu.h"

namespace Moho::UICustomAI {
void Menu::ResetPosition() {
    if (!group) return;
    x=int(unsigned(group->rect.x0)+30);
    y=group->rect.y0;
}

void Menu::Initialize() {
    initialized=true;
    open=false;
    scene=host.load?host.load("custom_ai","frontend_custom_ai"):nullptr;
    if (!scene) return;
    host.transitions.SetVisible(*scene,false);
    group=scene->Find("g_options");
    ResetPosition();
    blocker=scene->Find("blocker");
    if (blocker) blocker->order=1100;
    background=scene->Find("option_dropdown_bg");
    dropdown=scene->Find("lb_option_dropdown");
    scrollbar=scene->Find("option_scrollbar");
    up=scene->Find("option_scrollbar_up");
    down=scene->Find("option_scrollbar_down");
    downEnd=scene->Find("option_scrollbar_down_end");
    selection=nullptr;
    list.element=dropdown;
    list.font=host.listFont;
    if (dropdown) dropdown->SetVisible(false);
}
} // namespace Moho::UICustomAI