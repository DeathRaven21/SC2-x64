#include "customairange_fixture.h"
#include "../src/moho/CustomAIMenu.h"

namespace customairange {
using namespace Moho;
using namespace Moho::UICustomAI;
struct Native {
    Case t;
    Host host;
    Menu menu{host};
    AIOption<OptionRanges> range;
    AIOption<OptionSelection> choice;
    AIOptionBase source,missing;
    OptionControls controls,group;
    ui::Element elements[4],percent,caption;
    static void Setup() {}
    explicit Native(Case input) : t(input) {
        controls.bar=elements;controls.left=elements+1;controls.right=elements+2;
        controls.barActive=t.Active();controls.value=&percent;
        controls.bar->style.fill=t.Current();
        percent.style.text="pending";
        range.type=ECAIT_Range;
        range.preset=t.Preset();
        if (t.Reload()) range.reloadRequest="option";
        range.controls=&controls;
        range.value.SetBounds(t.Low(),t.High());
        range.value.value=.625f;
        group.value=&caption;
        caption.style.text="old caption";
        choice.type=ECAIT_Selection;choice.controls=&group;
        choice.value.selected="old";
        menu.index.ByElement(elements+t.Part())=&range;
        menu.index.ByRequest("theme")=&choice;
        menu.index.ByRequest("other")=&range;
        missing.reloadRequest="unused";
        source.reloadRequest=t.Request();
        source.changed=t.Change();
        OptionCategory category;
        category.options={&missing,&source};
        AddCategory(menu.categories,category);
    }
    void Invoke() { menu.SetRange(elements+t.Part(),t.RequireActive()); }
    void Trace() { Dump(elements[0].style.fill,range.value.value,percent.style.text,
                        choice.value.selected,caption.style.text); }
};
} // namespace customairange

int main(int argc,char** argv) { return customairange::Run<customairange::Native>(argc,argv); }