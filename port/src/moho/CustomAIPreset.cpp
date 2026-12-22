#include "CustomAIMenu.h"
#include "LuaUtility.h"
#include "UIStatusBar.h"
#include "gpg/Str.h"

namespace Moho::UICustomAI {
namespace {
void Apply(Menu& menu,ECustomAIDiff level) {
    menu.difficulty=level;
    for (auto& category:menu.categories) for (auto* base:category.options) {
        if (!base->preset) continue;
        switch (int(base->type)) {
        case ECAIT_Range: {
            auto& option=static_cast<AIOption<OptionRanges>&>(*base);
            auto& range=option.value;
            range.Set(range.Default(level));
            const float width=range.maximum-range.minimum;
            // An exactly zero span exits the entire preset update.
            if (width==0.f) return;
            ui::UIStatusBar bar;
            bar.SetValue((range.value-range.minimum)/width);
            if (auto* controls=option.controls) {
                if (controls->bar) controls->bar->style.fill=bar.fill;
                if (controls->value)
                    controls->value->style.text=gpg::STR_Printf("%.0f%%",double(range.value)*100.);
            }
            break;
        }
        case ECAIT_Selection: {
            auto& option=static_cast<AIOption<OptionSelection>&>(*base);
            auto& selection=option.value;
            const int index=selection.Default(level);
            if (index<=0 || std::size_t(index)>selection.names.size()) break;
            const auto& name=selection.names[index-1];
            selection.Select(name);
            if (option.controls && option.controls->value) option.controls->value->style.text=name;
            break;
        }
        case 2: {
            auto& option=static_cast<AIOption<float>&>(*base);
            auto it=option.defaults.find(level);
            if (it==option.defaults.end()) break;
            option.value=it->second;
            // The supplied image has "0.2f%" at 0x13b0b7c. The original
            // formatter emits the four literal characters for every value.
            if (option.controls && option.controls->value) option.controls->value->style.text="0.2f";
            break;
        }
        case ECAIT_String: {
            auto& option=static_cast<AIOption<std::string>&>(*base);
            auto it=option.defaults.find(level);
            if (it==option.defaults.end()) break;
            option.Set(it->second);
            if (option.controls && option.controls->value) option.controls->value->style.text=it->second;
            break;
        }
        }
    }
}
} // namespace

void Menu::ApplyPreset(ECustomAIDiff level) {
    if (!host.lua) return Apply(*this,level);
    auto module=LuaImport(host.lua,"/lua/ui/lobby/aitypes.lua");
    Apply(*this,level);
}
} // namespace Moho::UICustomAI