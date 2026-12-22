#include "../src/moho/ResearchDisplay.h"
#include "../src/moho/UserResearch.h"
#include "researchdisplay_fixture.h"

namespace researchdisplay {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    Scene tree;
    Element label,items[6];
    LayerList controls;
    UserArmy army;
    ResearchDisplay panel;
    explicit Native(int i) {
        label.name="label_research_points";
        label.style.text="old";
        if (!(i&1)) tree.AddLayer(label);
        panel.tree=&tree;
        panel.focus=[this,i]() -> const UserArmy* {return i%3==0?nullptr:&army;};
        panel.controls=&controls;
        panel.refresh=[this](Element* e){Draw(e?int(e-items):-1);};
        panel.Attach();
        for (int j=0;j<i%7;++j) {
            items[j].kind=buttons[j]?Kind::Button:Kind::Image;
            items[j].userData=int(ids[j]);
            controls.push_back(&items[j]);
        }
    }
    void Label(float value) {
        army.mVariable.mEconomy.mValues[0].mResearch=value;
        panel.Points();
        State(label.style.text,panel.pending);
    }
    void Change(unsigned id,float value) {
        army.mVariable.mEconomy.mValues[0].mResearch=value;
        panel.Changed(id);
        State(label.style.text,panel.pending);
    }
};
// A late frame must not call a destroyed view. Moving focus between
// live armies must not deliver the same change to both views.
static void Lifetime() {
    unsigned count=0;
    UserArmy a,b;
    a.mResearch[7].name=b.mResearch[7].name="LAND_WEAPONS";
    const UserArmy* focus=&a;
    ResearchChanges changes;
    changes[7].mWord0=1;
    {
        ResearchDisplay panel;
        panel.focus=[&]{return focus;};
        panel.refresh=[&](Element*){++count;};
        panel.Attach();
        panel.Attach();
        b.ApplyResearch(changes,&b);
        a.ApplyResearch(changes,&a);
        if (count!=1) std::abort();
        focus=&b;
        a.ApplyResearch(changes,&a);
        b.ApplyResearch(changes,&b);
        if (count!=2) std::abort();
    }
    b.ApplyResearch(changes,&b);
    if (count!=2 || UserResearchChange::Updates().First()) std::abort();
}
}
int main(int argc,char** argv) {
    researchdisplay::Lifetime();
    return researchdisplay::Run<researchdisplay::Native>(argc,argv);
}
