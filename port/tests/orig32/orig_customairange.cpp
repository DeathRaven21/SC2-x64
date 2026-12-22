#include "custom_ai_menu.h"
#include "../customairange_fixture.h"

namespace customairange {
using customaimenu::self;
struct Original {
    Case t;
    customaimenu::Menu menu;
    Option range{0},choice{1},source{3},missing{2};
    customaimenu::Label percent{"pending"},caption{"old caption"};
    U controls[11]{},group[10]{},bar[0xec/4]{},element[32]{},data[40]{};
    static void Setup() { customaimenu::Setup(); }
    explicit Original(Case input) : t(input) {
        controls[6]=P(&percent);controls[7]=P(bar);
        group[9]=P(&caption);
        bar[0x84/4]=1;
        bar[0xa4/4]=floats::Bits(t.Current());
        bar[0xb0/4]=t.Active();
        data[0x5c/4]=t.Part();
        element[0x48/4]=P(data);
        range.words[1]=t.Preset();
        range.words[2]=0;
        range.words[0x44/4]=floats::Bits(t.Low());
        range.words[0x48/4]=floats::Bits(t.High());
        range.words[0x4c/4]=floats::Bits(.625f);
        range.words[0x98/4]=P(controls);
        if (t.Reload()) Set(range.Address()+12,"option");
        choice.words[2]=1;choice.words[0xc8/4]=P(group);
        Set(choice.Address()+0x64,"old");
        Set(missing.Address()+12,"unused");
        Set(source.Address()+12,t.Request());
        Set(source.Address()+40,t.Change());
        menu.Element(P(element),range.Address());
        menu.Request("theme",choice.Address());
        menu.Request("other",range.Address());
        menu.Category({missing.Address(),source.Address()});
    }
    void Invoke() { Call(0xc37bf0,{},{P(element),t.RequireActive()}); }
    void Trace() { Dump(floats::FromBits(bar[0xa4/4]),floats::FromBits(range.words[0x4c/4]),percent.text,
                        Read(choice.Address()+0x64),caption.text); }
};
} // namespace customairange

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return customairange::Run<customairange::Original>(argc,argv);
}