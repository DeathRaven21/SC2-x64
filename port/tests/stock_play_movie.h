#pragma once
#include "stock_play_audio.h"
#include "../src/moho/D3DDevice.h"
#include "../src/moho/FrontendSkirmish.h"
#include "../src/moho/LuaTable.h"
#include "../src/moho/LuaUtility.h"
#include "../src/moho/MovieSystem.h"
#include "../src/moho/UISceneMovie.h"
#include "../src/moho/UsmVideo.h"
#include "../src/moho/PrimBatcher.h"
#include <chrono>
#include <thread>

namespace stockplay {
// Window-thread movie services shared by the menu and loading scene.
// Each scene owns its player until its last draw has completed.
struct WindowMovie {
    struct TestClock final : MovieCounter {
        std::uint64_t now=0;
        std::uint64_t Frequency() override { return 30000; }
        std::uint64_t Now() override { return now; }
    } clock;
    std::unique_ptr<MovieCodecHost> codec=CreateUsmVideoHost();
    MovieSystem system;
    MauiMovieHost player;
    void Start(CD3DDeviceResources& device,const CommandLine& command,bool test) {
        device.mDevice=&CD3DDevice::Get();
        system.device=device.mDevice;
        system.resources=&device;
        if (test) system.runtime.clock=&clock;
        else PlayerAudio::BindMovie(system.runtime);
        system.runtime.Initialize(*codec);
        player=system.Maui(&command);
    }
    static void WaitForUpload(ui::SceneMovie& video,CMovie& stream,unsigned before,
                              std::chrono::steady_clock::time_point timeout) {
        do {
            video.Update();
            if (stream.FrameIndex()!=before) return;
            if (std::chrono::steady_clock::now()>=timeout)
                throw std::runtime_error("Movie worker did not upload a new frame");
            std::this_thread::yield();
        } while (true);
    }
    // Drive one worker upload at a time in the hidden test so image changes
    // can be verified independently of the host's CPU and disk speed.
    void Advance(ui::SceneMovie& video,unsigned count) {
        auto& stream=dynamic_cast<CMovie&>(*video.player);
        auto timeout=std::chrono::steady_clock::now()+std::chrono::seconds(15);
        for (unsigned i=0;i<count;++i) {
            unsigned before=stream.FrameIndex();
            clock.now+=std::uint64_t(std::ceil(double(clock.Frequency())/stream.GetFrameRate()))+1;
            WaitForUpload(video,stream,before,timeout);
        }
    }
};
// The title and credits share the fullscreen movie rectangle. Keep the
// title worker paused under the credits so it resumes where it left off.
struct MenuBackground : WindowMovie {
    std::unique_ptr<ui::SceneMovie> control,credits;
    std::function<void()> finished;
    unsigned draws=0;
    std::weak_ptr<ID3DTextureSheet> firstPlane;

    bool Open(FrontendSkirmish& frontend,CD3DDeviceResources& device,const CommandLine& command,bool test) {
        auto* scene=frontend.front.background;
        if (!scene) return false;
        ui::Element* screen=nullptr;
        for (auto* item:scene->Layers()) {
            if (item->kind==ui::Kind::Movie) { screen=item;break; }
        }
        if (!screen) return false;
        Start(device,command,test);
        control=std::make_unique<ui::SceneMovie>(*screen,&player);
        // The PC scene has an unnamed movie element. Resolve its original
        // path from the same script as FrontendLifecycle::LoadSettings.
        auto* lua=frontend.host.state;
        auto settings=LuaImportedField(lua,"/lua/ui/frontendsettings.lua","frontend_settings");
        auto movie=LuaRawField(settings,"bg_movie");
        std::string path;
        if (movie.Push()) {
            if (auto* name=lua_tostring(lua,-1)) path=name;
            lua_pop(lua,1);
        }
        if (path.empty() || !control->Open(path.c_str(),false,true)) {
            control.reset();
            return false;
        }
        frontend.front.movie=frontend.host.runtime.movie=[this](ui::Element& e) -> ui::SceneMovie* {
            return control && &control->node==&e?control.get():nullptr;
        };
        auto& host=frontend.mainHost;
        host.pauseBackdrop=[this](bool pause) { if (control) control->Pause(pause); };
        host.creditsFinished=[this](std::function<void()> callback) { finished=std::move(callback); };
        host.creditsMovie=[this](const char* name) {
            auto next=std::make_unique<ui::SceneMovie>(control->node,&player);
            if (!next->Open(name,false,true)) return;
            next->loop=false;
            next->Play();
            credits=std::move(next);
            // The PC movie screen (0xc89450) mutes event categories except
            // VO. Leave the title track running under the movie so it resumes
            // at the right position on Escape or at the end of playback.
            SoundManager::Get().MuteExcept("VO");
            std::printf("Credits movie %s %dx%d %d frames\n",name,credits->player->Width(),
                        credits->player->Height(),credits->player->GetNumFrames());
        };
        control->loop=true;
        control->Play();
        auto& stream=*control->player;
        if (test) firstPlane=stream.Plane(0);
        std::printf("Title movie %dx%d %d frames %.3f fps\n",stream.Width(),stream.Height(),
                    stream.GetNumFrames(),double(stream.GetFrameRate()));
        return stream.IsLoaded() && stream.Plane(0) && stream.Plane(1) && stream.Plane(2);
    }
    void RestoreFirstTestFrame() {
        // Recreated movie planes are blank (0xa72fe0). A live clock
        // advances to the next picture, but a test at time zero needs
        // the original first picture again, without advancing the clock.
        if (system.runtime.clock!=&clock || clock.now || credits || !control || !control->playing) return;
        auto& stream=dynamic_cast<CMovie&>(*control->player);
        auto plane=stream.Plane(0);
        if (plane && plane==firstPlane.lock()) return;
        if (!plane || !stream.IsLoaded()) throw std::runtime_error("Missing title plane after reset");
        unsigned before=stream.FrameIndex();
        stream.Restart();
        WaitForUpload(*control,stream,before,std::chrono::steady_clock::now()+std::chrono::seconds(15));
        firstPlane=plane;
    }
    void CloseCredits() {
        if (!credits) return;
        credits.reset();
        SoundManager::Get().UnmuteAll();
    }
    void EndCredits() {
        CloseCredits();
        if (auto done=std::move(finished)) done();
    }
    void Update() {
        if (credits) {
            credits->Update();
            if (!credits->playing) EndCredits();
        } else if (control) control->Update();
    }
    void TestFrames(unsigned count) { Advance(credits?*credits:*control,count); }
    bool Draw(PrimBatcher& batch,const ui::Element& item) {
        if (control && &item==&control->node) {
            (credits?credits:control)->Draw(batch);
            ++draws;
        }
        return true;
    }
    void Close(FrontendSkirmish& frontend) {
        frontend.mainHost.pauseBackdrop={};
        frontend.mainHost.creditsMovie={};
        frontend.mainHost.creditsFinished={};
        frontend.front.movie={};
        frontend.host.runtime.movie={};
        finished={};
        CloseCredits();
        control.reset();
        system.runtime.Shutdown();
    }
};
} // namespace stockplay
