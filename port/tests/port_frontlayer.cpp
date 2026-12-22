#include "UIFrontEnd.h"
#include "GSMGameData.h"
#include "MauiEvent.h"
#include "scenemovie_native.h"
#include "frontlayer_fixture.h"

namespace frontlayer {
using namespace Moho;
struct Native {
    UIFrontEnd menu;
    ui::Scene background;
    ui::Element control;
    scenemovie::Sample sample;
    ui::SceneMovie movie{control,nullptr};
    explicit Native(U i):sample(i) {
        const auto& layer=menu.layer;
        Check(layer.kind==ui::Kind::Group && layer.visible && layer.enabled &&
              layer.children.empty() && layer.events.empty() && !layer.parent &&
              layer.name.empty() && layer.userData==0 && !layer.secondary && !layer.skipHit);
        Check(!menu.sessions->sessionResult && !menu.sessions->Stored() && !menu.sound.event && menu.sound.name.empty() &&
              !menu.background && !menu.rings && !menu.profileChanged && !menu.networkLost && !menu.dlcEnabled);
        menu.background=&background;
        menu.movie=[this](ui::Element& node) { Check(&node==&control);return &movie; };
        control.name=i&2?"movie":"other";
        if (i&4) background.AddLayer(control);
        if (i&8) movie.player=std::make_unique<scenemovie::Player>(sample);
        if (i&32) menu.layer.name="long dynamically allocated layer name";
    }
    bool Active() const { return menu.Active(); }
    void SetActive(bool value) { menu.SetActive(value); }
    void NoAction(U i) {
        MauiEvent event;
        event.type=decltype(event.type)(i%22);
        Check(!menu.Handle(event));
        menu.Update();
        menu.GameChanged(GSMGameData{});
    }
    void Pause(bool value) { menu.PauseMovie(value); }
};
} // namespace frontlayer
int main(int argc,char** argv) { return frontlayer::Run<frontlayer::Native>(argc,argv); }
