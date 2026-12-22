#include "optionsdropdown_fixture.h"
#include "../src/moho/OptionsMenu.h"
#include "../src/moho/MauiEvent.h"

namespace optionsdropdown {
using namespace Moho;
struct Native {
    OptionsMenuHost host;
    OptionsMenu menu{host};
    ui::Scene main,advanced;
    ui::Element controls[Count];
    ui::ListBox::Font font;
    static void Prepare() {}
    Native() {
        host.viewWidth=trial.Width();
        host.viewHeight=trial.Height();
        host.listFont=&font;
        font.height=trial.Font();
        font.externalLeading=trial.Leading();
        menu.menu=&main;
        menu.advanced=&advanced;
        menu.list=controls+List;
        menu.dropdown=controls+Group;
        for (int j=0;j<Count;++j) {
            auto& e=controls[j];
            e.name=names[j];
            (j==Advanced?advanced:main).AddLayer(e);
            e.rect={0,0,trial.Right(j),trial.Bottom(j)};
            if (j==List || j==Scroll) {
                e.rect={4,10,4+(j==List?152:202),j==List?32:155};
                e.visible=false;
                auto& box=menu.ListFor(e);
                box.Append("stale");
                box.selected=3;
                box.first=7;
            }
        }
        for (int j=0;j<2;++j) {
            auto& v=menu.values.emplace_back();
            v.label=controls+Normal+j;
            for (int n=0;n<trial.Choices(j);++n) {
                OptionsMenu::Choice choice;
                choice.text=Item(j,n);
                v.choices.push_back(std::move(choice));
            }
        }
    }
    void Press(const char* label,int key) {
        MauiEvent e;
        e.keyCode=key;
        Check(menu.Dispatch(OptionsAction::OptionButton,e,controls+Group,label));
    }
    void Dump() {
        State(int(menu.list-controls),menu.dropdownOwner?int(menu.dropdownOwner-controls):-1);
        for (int j:{List,Scroll}) {
            auto& e=controls[j];
            auto& box=menu.ListFor(e);
            Box(e.rect.x0,e.rect.y0,e.rect.x1,e.rect.y1,e.visible,e.userData,box.selected,box.first);
            for (auto& s:box.items) std::printf(" %s",s.c_str());
        }
    }
};
} // namespace optionsdropdown
int main(int argc,char** argv) { return optionsdropdown::Run<optionsdropdown::Native>(argc,argv); }
