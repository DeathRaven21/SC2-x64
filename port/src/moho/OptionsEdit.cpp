#include "OptionsMenu.h"
#include "Localization.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "UIStatusBar.h"
#include "gpg/Str.h"
#include <cmath>
#include <limits>

namespace Moho {
namespace {
constexpr auto selectCue="SC2/SC2/Interface/XBOX360/Skirmish/snd_UI_360_Skirmish_Generic_Select";
constexpr auto highlightCue="SC2/SC2/Interface/XBOX360/Skirmish/snd_UI_360_Skirmish_Generic_Highlight";
using Option=OptionsMenu::Option;

int Add(int x,int y) { return int(unsigned(x)+unsigned(y)); }
int Difference(int x,int y) { return int(unsigned(x)-unsigned(y)); }
int Truncate(float n) { return n>=-0x1p31f && n<0x1p31f?int(n):std::numeric_limits<int>::min(); }
void SetBar(ui::Element& e,float value) {
    ui::UIStatusBar bar;
    bar.SetValue(value);
    e.style.fill=bar.fill;
}

void UpdateOption(const Option& option) {
    auto callback=option.update;
    auto* lua=callback.State();
    if (!lua || LuaIsNil(callback)) return;
    if (!option.HasValue() || !callback.Push()) return;
    option.PushValue(lua);                                                     // 0xc687f0
    if (LuaCallback(lua,1,0,"update")) lua_pop(lua,1);
}
} // namespace

void OptionsMenu::Highlight(ui::Element* e,int state) {
    if (e && host.highlight && host.highlight(*e,state) && host.refresh) host.refresh(*e);
}
void OptionsMenu::HighlightArrows(int row,int state) {
    if (!page) return;
    for (auto* pattern:{"sel0%d_arrow_l","sel0%d_arrow_r"})
        Highlight(page->Find(gpg::STR_Printf(pattern,Add(row,1)).c_str()),state);
}
OptionsMenu::Option* OptionsMenu::RowValue(int row) {
    if (!page) return nullptr;
    for (auto* pattern:{"sel0%d_statusbar","value0%d"}) {
        auto* control=page->Find(gpg::STR_Printf(pattern,Add(row,1)).c_str());
        if (control) return unsigned(control->userData)<values.size()?&values[control->userData]:nullptr;
    }
    return nullptr;
}
void OptionsMenu::SelectRow(ui::Element* next) {
    if (selected) {
        Highlight(selected,0);
        HighlightArrows(selected->selectionIndex,0);
        if (selected!=next && host.selectionSound) host.selectionSound(highlightCue);
    }
    selected=next;
    if (!selected || !page) return;
    Highlight(selected,1);
    HighlightArrows(selected->selectionIndex,1);
    auto* value=RowValue(selected->selectionIndex);
    auto* label=page->Find("label_tooltip");
    if (!value || !label) return;
    label->SetVisible(!value->tooltip.empty());
    if (label->visible) {
        auto* key=value->tooltip.c_str();
        label->style.text=host.localize?host.localize("options",key):key;
    }
}

void OptionsMenu::DisplayValues() {
    if (values.empty() && host.displayValues) {
        host.displayValues();
        return;
    }
    for (auto& v:values) {
        if (v.bar)
            SetBar(*v.bar,float(Difference(v.number,v.minimum))/float(Difference(v.maximum,v.minimum)));
        else if (v.label && unsigned(v.index)<v.choices.size()) v.label->style.text=v.choices[v.index].text;
        if (v.pending) {
            v.pending=false;
            UpdateOption(v);
        }
    }
    if (host.controller) {
        if (!page) return;
        // The selection lookup format ends after a bare percent. The CRT
        // emits the same name on each pass. Only the arrow names vary.
        for (int row=0;row<9;++row)
            if (page->Find("selection0")!=selected) HighlightArrows(row,0);
        SelectRow(selected);
        return;
    }
    for (auto& v:values) if (v.key=="lock_fullscreen_cursor_to_window") {
        if (v.label) {
            if (!host.fullscreen) v.label->style.text=LOC(host.lua,"<LOC _Off>Off");
            if (auto* parent=static_cast<ui::Element*>(v.label->parent)) {
                parent->enabled=host.fullscreen;
                if (host.refresh) host.refresh(*parent);
            }
        }
        break;
    }
}

ui::ListBox& OptionsMenu::ListFor(ui::Element& widget) {
    auto& box=lists[&widget];
    box.element=&widget;
    if (!box.font) box.font=host.listFont;
    return box;
}

void OptionsMenu::OpenDropDown(ui::Element& label) {
    if (!list || !menu) return;
    int width=host.viewWidth?host.viewWidth:menu->width;
    int height=host.viewHeight?host.viewHeight:menu->height;
    auto position=[&](ui::Element& e) {
        int w=Difference(e.rect.x1,e.rect.x0),h=Difference(e.rect.y1,e.rect.y0);
        int right=label.rect.x1,top=label.rect.y1;
        if (Difference(right,w)<0) right=w;
        if (right>width) right=width;
        e.SetRect({Difference(right,w),top,right,Add(top,h)},true);
    };
    position(*list);
    for (auto& v:values) if (v.label==&label) {
        const auto& first=ListFor(*list);
        float leading=first.Leading();
        int line=first.font?Truncate(first.font->height+leading):0;
        if (line<=0) return;
        int space=Difference(Difference(height,Truncate(leading)),list->rect.y0);
        // The original compares the available row count as unsigned.
        bool scroll=v.choices.size()>unsigned(space/line)-1u;
        if (scroll) {
            list=menu->Find("dropdown_scrollbox");
            if (!list) return;
            position(*list);
        }
        auto& box=ListFor(*list);
        box.Clear();
        dropdownOwner=&label;
        list->userData=int(&v-values.data());
        for (auto& c:v.choices) box.Append(c.text.c_str());
        if (!scroll) box.Fit(false);
        list->SetVisible(true);
        break;
    }
}

void OptionsMenu::Choose(int option,int choice) {
    CloseDropDown();
    if (unsigned(option)>=values.size()) return;
    auto& v=values[option];
    v.index=choice;
    v.pending=v.changed=true;
    DisplayValues();
}

void OptionsMenu::CycleRow(int row,bool previous) {
    auto* v=RowValue(row);
    if (!v) return;
    v->changed=true;
    if (v->bar) {
        StepSlider(v->bar->name.c_str(),!previous);
        return;
    }
    if (host.selectionSound) host.selectionSound(selectCue);
    int last=int(v->choices.size())-1;
    if (previous) v->index=v->index?v->index-1:last;
    else v->index=v->index==last?0:v->index+1;
    DisplayValues();
}

void OptionsMenu::SelectNumber(const std::string& key,int number,bool silent) {
    for (auto& v:values) if (v.key==key) {
        for (int i=0;i<int(v.choices.size());++i) if (v.choices[i].number==number) {
            v.index=i;
            v.changed=true;
            if (!silent) v.pending=true;
        }
        break;
    }
    DisplayValues();
}

void OptionsMenu::MarkChanged(const std::string& key) {
    for (auto& v:values) if (v.key==key) v.changed=v.pending=true;
    DisplayValues();
}

void OptionsMenu::StepSlider(const char* control,bool increase) {
    if (auto* bar=page?page->Find(control):nullptr) for (auto& v:values) if (v.bar==bar) {
        auto range=float(Difference(v.maximum,v.minimum));
        float step=v.increment?float(v.increment)/range:.05f;
        SetBar(*bar,bar->style.fill+(increase?step:-step));
        auto before=v.number;
        v.changed=v.pending=true;
        v.number=Add(v.minimum,Truncate(std::nearbyint(range*bar->style.fill)));
        if (v.number!=before && host.selectionSound) host.selectionSound(selectCue);
        break;
    }
    DisplayValues();
}

void OptionsMenu::ReadSlider(const char* control) {
    if (auto* bar=page?page->Find(control):nullptr) for (auto& v:values) if (v.bar==bar)
        v.number=Truncate(float(Difference(v.maximum,v.minimum))*bar->style.fill+float(v.minimum));
}

void OptionsMenu::ResetGroup(const std::string& group) {
    for (auto& v:values) if (v.group==group) {
        if (!v.choices.empty()) v.index=v.defaultIndex;
        else if (v.type==Type::Number) v.number=v.defaultNumber;
        v.changed=v.pending=true;
    }
    DisplayValues();
}
} // namespace Moho
