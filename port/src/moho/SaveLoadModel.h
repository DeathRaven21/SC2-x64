#pragma once
#include "SaveLoadPanel.h"
#include <cmath>
#include <utility>

namespace Moho::ui::saveui {

using Mode=SaveLoadPanel::Mode;
using Action=SaveLoadPanel::Action;
using Result=SaveLoadPanel::Result;

// The PC manager receives the button number from the event, and reads the
// selected item from the list control. The label and action are independent.
struct Manager {
    Mode mode=Mode::Save;
    std::vector<std::string> entries;
    int selected=-1;
    std::string text;
    unsigned anchor=0,caret=0;

    const char* Title() const { return mode==Mode::Save?"save_title":"load_title"; }
    const char* Primary() const { return mode==Mode::Save?"button_save":"button_load"; }
    static constexpr const char* secondary="button_delete";
    static constexpr const char* close="button_close";

    // The x86 control tests the whole remaining row against the available
    // height. A partially visible final line cannot be selected.        0xb1d8b0
    int Row(int top,int bottom,float line,float y,int first) const {
        if (!(line>0)) return -1;
        float index=(y-float(top))/line;
        unsigned n=unsigned(int(index)+first);
        if (n>=entries.size() || float(bottom-top)-std::floor(index)*line<line) return -1;
        return int(n);
    }
    std::string Name(int index) const {                                        // 0xb1d140
        return unsigned(index)<entries.size()?entries[index]:std::string{};
    }
    void Edit(std::string value) {                                             // 0xb15bd0
        text=std::move(value);
        anchor=0;
        caret=unsigned(text.size()); // All accepted file names are ASCII.
    }
    void Select(int index) {                                                    // 0xc90a70
        selected=index;
        if (index!=-1) Edit(Name(selected));
    }
    Result Accept(unsigned button) const {                                     // 0xc90850
        if (button==1) {
            if (mode==Mode::Save) return {Action::Save,text+".sav"};
            if (selected!=-1) return {Action::Load,Name(selected)+".sav"};
        }
        return {};
    }
    Result Cancel(unsigned button) const {                                     // 0xc909f0
        if (button==1) return {Action::Cancel,{}};
        return {};
    }
};

} // namespace Moho::ui::saveui
