#include "stock_splash.h"
#include "../src/moho/D3DDeviceResources.h"
#include "../src/moho/VirtualFileSystem.h"
#include "../src/moho/Joystick.h"
#include <cstdio>
#include <string>
#include <vector>

namespace {
using namespace Moho;
void Check(bool value,const char* step) {
    if (!value) throw std::runtime_error(step);
}
using Paths=std::vector<std::string>;
const Paths full={
    "/movies/black_SE.sfd","/movies/gpglogo.sfd","/movies/FMV_AMD.sfd",
    "/movies/FMV_Criware.sfd","/movies/FMV_Alienware.sfd",
    "/movies/none","/movies/none","/movies/none","/movies/none","/movies/FMV_Legal.sfd"
};
enum class Route { Play,NoLogo,Escape,Enter,Space,Left,Right,A,Start,Middle,Missing,Cancel,Empty,Slow };

struct Clip final : IMauiMoviePlayer {
    Paths& opened;
    Route route;
    unsigned tick=0;
    bool playing=false;
    mutable unsigned polls=0;
    static inline int live=0;
    static inline unsigned started=0;
    Clip(Paths& names,Route mode):opened(names),route(mode) { ++live; }
    ~Clip() override { --live; }
    bool Open(const char* name,bool stream,int sub,int audio) override {
        Check(stream && sub==-1 && audio==-1,"startup stream selection");
        opened.emplace_back(name);
        return route!=Route::Empty && opened.back()!="/movies/none" &&
               (route!=Route::Missing || opened.back()!=full[2]);
    }
    void Play(int) override { playing=true;++started; }
    void Stop() override { playing=false; }
    void Pause(bool v) override { playing=!v; }
    void Restart() override { tick=0;playing=true; }
    bool IsLoaded() const override { return route!=Route::Slow || ++polls>=4; }
    bool IsFinished() const override { return tick>=3; }
    void Update(bool) override { if (playing) ++tick; }
    int Width() const override { return 1280; }
    int Height() const override { return 720; }
    int GetNumFrames() const override { return 3; }
    float GetFrameRate() const override { return 30; }
    const std::string& Subtitle() const override { static const std::string empty;return empty; }
    std::shared_ptr<ID3DTextureSheet> Plane(unsigned) override { return {}; }
};
void Test(Route mode) {
    std::printf("splash %d ",int(mode));
    Paths movies;
    Clip::started=0;
    CD3DDeviceResources res;
    CUserPrefs profile;
    if (mode==Route::NoLogo) profile.WriteBool("movie.nologo",true);
    MauiMovieHost host;
    host.create=[&] {return std::make_unique<Clip>(movies,mode);};
    int state=UIConsole::Get().state;
    {
        stocksplash::Opening open(profile,res);
        open.Start(host,1280,768);
        auto step=[&] {open.Tick(1.f/30);};
        auto& input=open.Root().Input();
        auto key=[&](int code,EMauiEventType type=MET_KeyDown) {
            MauiKeyEvent event{type,code,code};
            input.HandleKey(event);
        };
        using Mouse=MauiMouseMessage;
        auto click=[&](Mouse button) {
            MauiMouseEvent event{button,600,330,button==Mouse::LeftDown,button==Mouse::MiddleDown,
                                 button==Mouse::RightDown};
            input.HandleMouse(event,{});
        };
        auto pad=[&](int button,int type) {
            Joystick::State buttons{};
            JoystickEvent event(buttons);
            event.button=button;
            event.type=type;
            buttons.buttons[button]=type==Joystick::Press;
            input.HandleJoystick(event);
        };
        if (mode==Route::NoLogo) {
            Check(open.Done() && movies.empty() && !Clip::started,"movie.nologo");
        } else if (mode==Route::Empty) {
            Check(open.Done() && movies==full && !Clip::started,"missing all startup movies");
        } else {
            step();
            auto* movie=open.Movie();
            Check(movie && !open.VisiblePointer() && MAUI_InputCaptures().Any() &&
                  MAUI_JoystickFocus() && !open.Done(),"splash capture");
            if (mode==Route::Slow) Check(!movie->mPlaying,"waiting for stream");
            else Check(movie->mPlaying,"started playback");
            Check(movie->mLeft.Get()==0 && movie->mTop.Get()==24 && movie->mRight.Get()==1280 &&
                  movie->mBottom.Get()==744,"preserve movie aspect ratio");
            key('X');
            key(27,MET_KeyUp);
            pad(EMJB_A,Joystick::Press);
            pad(EMJB_B,Joystick::Release);
            click(Mouse::MiddleDown);
            click(Mouse::LeftUp);
            Check(movies==Paths{full.front()} && !open.Done(),"ignored input");
            if (mode==Route::Play || mode==Route::Missing || mode==Route::Slow) {
                for (int i=0;i<100 && !open.Done();++i) step();
                Check(movies==full && Clip::started==(mode==Route::Missing?5u:6u),"movie sequence");
            } else if (mode!=Route::Cancel) {
                Paths expected{full.front()};
                if (mode==Route::Middle) {
                    for (int i=0;i<24 && movies.size()<3;++i) step();
                    expected.insert(expected.end(),full.begin()+1,full.begin()+3);
                }
                auto skip=[&] {
                    switch (mode) {
                    case Route::Enter: key(13);break;
                    case Route::Space: key(32);break;
                    case Route::Left: click(Mouse::LeftDown);break;
                    case Route::Right: click(Mouse::RightDown);break;
                    case Route::A: pad(EMJB_A,Joystick::Release);break;
                    case Route::Start: pad(EMJB_Start,Joystick::Release);break;
                    default: key(27);
                    }
                };
                skip();
                step();
                expected.push_back(full.back());
                Check(!open.Done() && movies==expected && open.Movie() && open.Movie()->mPlaying,
                      "first skip to legal screen");
                skip();
                Check(open.Done() && movies==expected,"second skip left splash");
            }
        }
        if (mode!=Route::Cancel)
            Check(open.Done() && open.VisiblePointer() && !MAUI_InputCaptures().Any(),"end of startup");
    }
    Check(!Clip::live && !MAUI_InputCaptures().Any() && !MAUI_JoystickFocus() &&
          !MauiFrameInput::HoveredControl() && UIConsole::Get().frames.empty() &&
          UIConsole::Get().state==state,"splash cleanup");
    std::printf("opened %zu started %u clean\n",movies.size(),Clip::started);
}
}
int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        auto fs=DISK_CreateFileSystem({},".");
        for (auto name:{"bp.scd","lua.old","loc_US.scd"}) fs->AddSearchPath(name,"/",false);
        DISK_SetFileSystem(std::move(fs));
        for (auto route:{Route::Play,Route::NoLogo,Route::Escape,Route::Enter,Route::Space,
                         Route::Left,Route::Right,Route::A,Route::Start,Route::Middle,
                         Route::Missing,Route::Cancel,Route::Empty,Route::Slow}) Test(route);
        std::puts("PC splash playback, skip, missing clips and cancellation passed");
        return 0;
    } catch(const std::exception& e) {
        std::fprintf(stderr,"startup: %s\n",e.what());
        return 1;
    }
}
