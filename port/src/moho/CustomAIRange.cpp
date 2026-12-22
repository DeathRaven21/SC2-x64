#include "CustomAIMenu.h"
#include "UIStatusBar.h"
#include "gpg/Str.h"
#include <limits>

namespace Moho::UICustomAI {
// The change string can be absent from the displayed menu choices. The
// original writes it directly instead of calling the validated selector.
void Menu::RefreshPreset() {
    for (const auto& category:categories) for (const auto* source:category.options) {
        auto* target=index.Find(source->reloadRequest);
        if (!target || target->type!=ECAIT_Selection) continue;
        auto& entry=static_cast<AIOption<OptionSelection>&>(*target);
        if (entry.controls && entry.controls->value)
            entry.controls->value->style.text=source->changed;
        entry.value.selected=source->changed;
    }
}

void Menu::SetRange(ui::Element* trigger,bool requireActive) {
    auto* option=index.ByElement(trigger);
    if (!option || option->type!=ECAIT_Range) return;
    auto& entry=static_cast<AIOption<OptionRanges>&>(*option);
    auto* group=entry.controls;
    if (!group || !group->bar || (requireActive && !group->barActive)) return;

    const float current=group->bar->style.fill;
    float next=0;
    if (trigger==group->bar) {
        // CVTTSS2SI yields INT_MIN on NaN and integer overflow.
        const float n=current*200.f;
        const int step=n>=-2147483648.f && n<2147483648.f?int(n):std::numeric_limits<int>::min();
        next=float(step)*.005f;
    } else if (trigger==group->left) next=current-.005f;
    else if (trigger==group->right) next=current+.005f;
    ui::UIStatusBar bar;
    bar.SetValue(next);
    group->bar->style.fill=bar.fill;
    auto& range=entry.value;
    range.Set((range.maximum-range.minimum)*bar.fill+range.minimum);
    if (group->value) group->value->style.text=gpg::STR_Printf("%.0f%%",double(range.value)*100.);
    if (entry.reloadRequest.empty() && entry.preset) RefreshPreset();
}
} // namespace Moho::UICustomAI