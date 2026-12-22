#include "../src/moho/ConstructionController.h"
#include "constructscene_fixture.h"

namespace constructscene {
using namespace Moho;
struct Native {
    Trial trial;
    ui::Scene scene;
    ui::Element controls[Count];
    ui::ConstructionHost host;
    explicit Native(Trial t):trial(t) {
        scene.visible=t.Visible();
        scene.active=t.Active();
        for (unsigned i=0;i<Count;++i) {
            auto& c=controls[i];
            c.name=Name(i);
            c.id=i;
            c.visible=t.Shown(i);
            if (i==26 || i==27) {
                c.checked=true;
                c.enabled=t.Enabled(i);
                c.buttonState=t.State(i);
            }
            if (i>=52) controls[Parent(i)].children.push_back(&c);
            if (t.Present(i)) scene.AddLayer(c);
        }
        host.controller=t.Pad();
        host.load=[this](const char* alias,const char* name) {
            Header(alias,name);
            return &scene;
        };
        host.remove=Close;
        host.bind=[](const char* name,ui::ConstructionAction action) { Bind(name,unsigned(action)); };
        host.unbind=Unbind;
        host.transitions.hide=[this](ui::Scene& s) { Check(&s==&scene);std::printf(" hide"); };
        host.radio.texture=[](ui::Element& item,unsigned texture) { Texture(item.id,texture); };
    }
    static unsigned Id(const ui::Element* item) { return item?item->id:~0u; }
    void Run() {
        UserUnit unit;
        ScopedWeakPtr<UserEntity> other;
        {
            ui::ConstructionController panel(host);
            Check(!panel.scene && panel.builders.empty() && !panel.selected.Get() &&
                  panel.tab==ui::ConstructionTab::Units && !panel.offset && !panel.unitCap &&
                  panel.cargo.empty() && !panel.background);
            for (const auto& s:panel.slots) Check(!s.button && !s.icon && !s.idle && !s.background);
            panel.selected.Set(&unit);
            if (trial.n&2) other.Set(&unit);
            panel.Initialize();
            Check(panel.scene==&scene && !panel.active);
            std::printf(" %u %u %s %u %u",unsigned(scene.visible),unsigned(scene.active),
                        panel.iconDirectory.c_str(),Id(panel.unitCap),Id(panel.background));
            for (const auto& s:panel.slots)
                for (auto* cell:{s.button,s.icon,s.idle,s.background}) std::printf(" %u",Id(cell));
            for (unsigned i=0;i<Count;++i) Element(i,controls[i].visible,controls[i].checked);
            panel.Shutdown();
            Check(!panel.scene && !panel.unitCap && !panel.background && panel.builders.empty() &&
                  panel.cargo.empty());
            for (const auto& s:panel.slots) Check(!s.button && !s.icon && !s.idle && !s.background);
        }
        if (trial.n&2) Check(other.Get()==&unit);
        other.Set(nullptr);
        Check(!static_cast<UserEntity&>(unit).mWeakHead);
    }
};
} // namespace constructscene

int main(int argc,char** argv) {
    return constructscene::Run<constructscene::Native>(argc,argv);
}
