#include "hudcontrols_fixture.h"
#include "../src/moho/HudCommandControls.h"

namespace hudcontrols {
using namespace Moho;
struct Native {
    ui::Scene scene;
    ui::Element items[Count];
    ui::HudCommandControls bar{scene};
    explicit Native(Trial t) {
        for (int i=0;i<Count;++i) {
            auto& e=items[i];
            e.name=names[i];
            e.enabled=e.visible=t.State(i);
            if (t.Present(i)) scene.AddLayer(e);
        }
    }
    void SetCommon(U caps) {
        bar.SetCommon(caps,[this](ui::Element& item) { Refresh(int(&item-items),item.enabled); });
    }
    void Show(const char* key) {
        Need(bar.ShowTooltip(key,Localize));
        if (!items[Label].style.text.empty()) LabelText(items[Label].style.text);
    }
    void Toggle(U button) { Need(bar.ToggleFire(int(button))); }
    void Choose(U button,const char* key) {
        Need(bar.ChooseFire(int(button),key,[](EFireState state) { Sent(U(state)); }));
    }
    void Hide(bool source) {
        Need(bar.HideTooltip());
        Need(bar.HideAbilityTooltip(source?&items[Move]:nullptr,
                                     scene.Find(names[First]),scene.Find(names[Second])));
    }
    void Report() {
        U bits=0;
        for (int i=0;i<Count;++i) bits|=U(i<6?items[i].enabled:items[i].visible)<<i;
        std::printf(" %03x",bits);
    }
};
} // namespace hudcontrols
int main(int argc,char** argv) { return hudcontrols::Run<hudcontrols::Native>(argc,argv); }
