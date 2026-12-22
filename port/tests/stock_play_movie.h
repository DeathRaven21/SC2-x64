#pragma once
#include "../src/moho/D3DDevice.h"
#include "../src/moho/FrontendSkirmish.h"
#include "../src/moho/MovieSystem.h"
#include "../src/moho/UISceneMovie.h"
#include "../src/moho/UsmVideo.h"
#include "../src/moho/PrimBatcher.h"

namespace stockplay {
// The movie control consumes the original Y, U and V sheets on the UI
// thread. CMovie owns the decode worker and drains it before releasing
// the uploaded planes and the compressed stream.
struct MenuBackground {
    std::unique_ptr<MovieCodecHost> codec=CreateUsmVideoHost();
    MovieSystem system;
    MauiMovieHost player;
    std::unique_ptr<ui::SceneMovie> control;
    unsigned draws=0;

    bool Open(FrontendSkirmish& frontend,CD3DDeviceResources& device,const CommandLine& command) {
        auto* scene=frontend.front.background;
        if (!scene) return false;
        ui::Element* screen=nullptr;
        for (auto* item:scene->Layers()) {
            if (item->kind==ui::Kind::Movie) { screen=item;break; }
        }
        if (!screen) return false;
        device.mDevice=&CD3DDevice::Get();
        system.device=device.mDevice;
        system.resources=&device;
        system.runtime.Initialize(*codec);
        player=system.Maui(&command);
        control=std::make_unique<ui::SceneMovie>(*screen,&player);
        std::printf("Background control %s file %s rect %d %d %d %d\n",screen->name.c_str(),
                    control->path.c_str(),screen->rect.x0,screen->rect.y0,screen->rect.x1,screen->rect.y1);
        if (!control->Open("/movies/FMV_FRONTEND.sfd",false,true)) {
            control.reset();
            return false;
        }
        frontend.front.movie=frontend.host.runtime.movie=[this](ui::Element& e) -> ui::SceneMovie* {
            return control && &control->node==&e?control.get():nullptr;
        };
        frontend.mainHost.pauseBackdrop=[this](bool pause) { if (control) control->Pause(pause); };
        control->loop=true;
        control->Play();
        auto& stream=*control->player;
        std::printf("Title movie %dx%d %d frames %.3f fps\n",stream.Width(),stream.Height(),
                    stream.GetNumFrames(),double(stream.GetFrameRate()));
        return stream.IsLoaded() && stream.Plane(0) && stream.Plane(1) && stream.Plane(2);
    }
    void Update() {
        if (control) control->Update();
    }
    bool Draw(PrimBatcher& batch,const ui::Element& item) {
        if (control && &item==&control->node) {
            control->Draw(batch);
            ++draws;
        }
        return true;
    }
    void Close(FrontendSkirmish& frontend) {
        frontend.mainHost.pauseBackdrop={};
        frontend.front.movie={};
        frontend.host.runtime.movie={};
        control.reset();
        system.runtime.Shutdown();
    }
};
} // namespace stockplay
