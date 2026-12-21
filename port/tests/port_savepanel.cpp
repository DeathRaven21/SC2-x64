#include "savepanel_fixture.h"
#include "../src/moho/SaveLoadModel.h"

namespace savepanel {
struct Native {
    const Case& test;
    Moho::ui::saveui::Manager menu;
    explicit Native(const Case& test):test(test) {
        using Mode=Moho::ui::SaveLoadPanel::Mode;
        menu.mode=test.load?Mode::Load:Mode::Save;
        menu.entries=test.names;
    }
    void Open() {
        std::printf("%d %s %s %s %s ",!test.load,menu.Title(),menu.Primary(),menu.secondary,menu.close);
    }
    int Row(float y) const {
        return menu.Row(test.top,test.top+test.height,test.advance+test.leading,y,test.first);
    }
    void Select(int index) {
        menu.Select(index);
        std::printf("'%s' %u %u ",menu.text.c_str(),menu.anchor,menu.caret);
    }
    void Confirm(U button) {
        auto chosen=menu.Accept(button);
        std::printf("%u %s ",unsigned(chosen.action),chosen.name.c_str());
    }
    void Cancel(U button) { std::printf("%u",unsigned(menu.Cancel(button).action)); }
};
}
int main(int argc,char** argv) {
    return savepanel::Run<savepanel::Native>(argc>1?std::atoi(argv[1]):512);
}
