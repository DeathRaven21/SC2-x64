#pragma once
#include "stock_play_splash.h"

namespace stockplay {
inline void ExerciseSplash(FrontendWindow& screen) {
    auto& host=screen.host;
    Require(!IsWindowVisible(host.window) && screen.path,"Hidden splash check");
    auto clean=[&] {
        Require(!MAUI_InputCaptures().Any() && !MAUI_JoystickFocus() &&
                UIConsole::Get().frames.empty() && !MauiFrameInput::HoveredControl() &&
                host.events.empty() && !host.quit && !IsWindowVisible(host.window),"Startup input cleanup");
    };
    {
        SplashWindow skip(screen);
        skip.Start(true);
        skip.opening.Tick(1.f/30);
        auto* first=skip.opening.Movie();
        Require(first && first->mPlaying && first->GetNumFrames()==94,"Publisher before skip");
        host.Post(WM_KEYDOWN,'X');
        host.Post(WM_KEYUP,'X');
        host.Post(WM_RBUTTONDOWN,MK_RBUTTON,MAKELPARAM(630,340));
        host.Post(WM_RBUTTONUP,0,MAKELPARAM(630,340));
        skip.Poll();
        skip.opening.Tick(1.f/30);
        auto* legal=skip.opening.Movie();
        Require(!skip.opening.Done() && legal && legal->mPlaying && legal->GetNumFrames()==92 &&
                std::abs(legal->GetFrameRate()-30.f)<.0005f,"Right click to legal screen");
        std::printf("Startup legal clip %d frames %.8f fps\n",legal->GetNumFrames(),double(legal->GetFrameRate()));
        skip.Draw();
        host.Post(WM_KEYDOWN,VK_ESCAPE);
        host.Post(WM_KEYUP,VK_ESCAPE);
        skip.Poll();
        Require(skip.opening.Done() && skip.opening.VisiblePointer(),"Escape to title");
    }
    clean();
    {
        unsigned clips=0,requests=0,captures=0;
        SplashWindow view(screen);
        auto& opening=view.opening;
        auto& clock=view.video.clock;
        view.video.system.resolve=[&](const char* name) {
            std::string file=DISK_GetFileSystem()->Resolve(name);
            ++requests;
            if (!file.empty()) ++clips;
            std::printf("Startup request %u %s found %u\n",requests,name,unsigned(!file.empty()));
            return file;
        };
        view.Start(true);
        auto deadline=SplashWindow::Clock::now()+std::chrono::seconds(450);
        unsigned last=0,delivered=0,total=0;
        bool pending=false;
        while (!opening.Done()) {
            view.Poll();
            Require(!host.quit && !IsWindowVisible(host.window) && !view.device,"Isolated splash player");
            Require(SplashWindow::Clock::now()<deadline,"Splash frame timeout");
            auto* movie=opening.Movie();
            auto* stream=movie?dynamic_cast<CMovie*>(movie->mMovie.get()):nullptr;
            if (!stream || !movie->mPlaying) {
                opening.Tick(1.f/30);
                continue;
            }
            unsigned count=unsigned(stream->GetNumFrames());
            unsigned frame=stream->FrameIndex();
            if (clips!=last) {
                last=clips;
                delivered=1;
                ++total;
                std::printf("Startup clip %u %dx%d %u frames %.3f fps\n",clips,stream->Width(),
                            stream->Height(),count,double(stream->GetFrameRate()));
                Require(count>1 && stream->GetFrameRate()>0 && stream->Plane(0) && stream->Plane(1) &&
                        stream->Plane(2) && !opening.VisiblePointer(),"Startup planes and cursor");
            }
            // FrameIndex is a rotating upload slot. Advance the test clock
            // only after seeing the next slot, including on a busy disk.
            if (!pending) {
                if (captures<clips && delivered>=count/2) {
                    std::string name=std::string(screen.path)+"."+std::to_string(clips)+".png";
                    view.Draw(name.c_str());
                    ++captures;
                } else if (delivered==1 || delivered==count) view.Draw();
                clock.now+=std::uint64_t(std::ceil(double(clock.Frequency())/stream->GetFrameRate()))+1;
            }
            opening.Tick(pending?0.f:1/stream->GetFrameRate());
            if (opening.Done() || clips!=last || !opening.Movie() || opening.Movie()->mMovie.get()!=stream ||
                stream->IsFinished()) {
                pending=false;
                Require(delivered==count,"Complete movie before advancing");
            } else if (stream->FrameIndex()!=frame) {
                pending=false;
                ++delivered;
                ++total;
            } else {
                pending=true;
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        }
        std::printf("Startup %u requests %u clips %u frames %u captures\n",requests,clips,total,captures);
        Require(opening.VisiblePointer() && requests==10 && clips==6 && total==819 && captures==6,
                "Complete PC startup");
    }
    clean();
    screen.Open(true);
    screen.Poll();
    screen.Tick(1.f/30);
    screen.background.TestFrames(12);
    screen.Draw(".title.png");
    Require(screen.menu.active && !screen.dialog.IsOpen() && !screen.Ready() &&
            !host.quit && !IsWindowVisible(host.window),"Fresh title after startup");
    screen.library.Verify();
    std::puts("Startup skip, movies and title handoff passed");
}
} // namespace stockplay
