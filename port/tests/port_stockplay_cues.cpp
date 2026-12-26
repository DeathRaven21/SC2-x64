// Explicit, short playback test for the Windows player audio path.
#define NOMINMAX
#include <windows.h>
#include "stock_play_audio.h"
#include "../src/moho/CameraImpl.h"
#include <chrono>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <cstdio>
#include <thread>
using namespace Moho;
using namespace stockplay;
namespace {
struct Cue { int tick; const char* label; const char* bus; int length; const char* name; };
constexpr Cue cues[]={
    {20,"menu","UI",9,"SC2/SC2/Interface/Frontend/snd_UI_PC_Frontend_Select"},
    {35,"select","SoundFX",9,"SC2/SC2/Selection/snd_GENERIC_Select_LAND"},
    {50,"move","SoundFX",9,"SC2/SC2/Commanders/UEF/UUL0001/snd_UUL0001_ACU_Move_Step"},
    {65,"halt","SoundFX",9,"SC2/SC2/Commanders/UEF/UUL0001/snd_UUL0001_ACU_Move_Stop"},
    {80,"weapon","SoundFX",10,"SC2/SC2/Units/UEF/UUL0101/snd_UUL0101_Tank_Cannon_Dbl"},
    {96,"explosion","SoundFX",11,"SC2/SC2/Units/UEF/UUL0101/snd_UUL0101_Tank_Destroy"},
    {114,"voice","VO",21,"SC2/VOC/COMPUTER/VOC_SC2_COMPUTER"},
    {143,"result","music",22,"SC2/MUSIC/MP/Win"},
    {173,"lose","music",22,"SC2/MUSIC/MP/Lose"},
};
void selectBus(const std::string& bus) {
    auto& m=SoundManager::Get();
    for(auto b:{"UI","VO","music","SoundFX"}) {
        m.SetCategoryMute(b,bus!=b);
        m.SetCategoryVolume(b,1);
    }
}
long long qpc() {
    LARGE_INTEGER n,hz;
    QueryPerformanceCounter(&n);
    QueryPerformanceFrequency(&hz);
    auto q=n.QuadPart/hz.QuadPart,r=n.QuadPart%hz.QuadPart;
    return q*10000000 + r*10000000/hz.QuadPart;
}
void mark(const char* action,int tick,const Cue* c=nullptr) {
    std::printf("CUE %lld\t%s ",qpc(),action);
    if(c) std::printf("%s %d true %.8g\n",c->label,tick,SoundManager::Get().CategoryVolume(c->bus));
    else if(!std::strcmp(action,"READY"))
        std::printf("%d %.8g\n",tick,SoundManager::Get().CategoryVolume("master"));
    else std::printf("%d\n",tick);
    std::fflush(stdout);
}
}
int main(int argc,char** argv) try {
    const bool close=argc==3 && !std::strcmp(argv[2],"--near");
    if ((argc!=2 && !close) || std::strcmp(argv[1],"--listen")) {
        std::fprintf(stderr,"Pass --listen [--near] to play nine short test cues at 5 percent master volume.\n");
        return 2;
    }
    auto data=std::filesystem::current_path().parent_path()/"gamedata";
    PlayerAudio player(data.string().c_str(),false);
    if(!PlayerAudio::Enabled()) throw std::runtime_error("Player sound unavailable");
    auto& m=SoundManager::Get();
    m.chanceRandom=[] { return 0; };
    m.SetCategoryVolume("master",0);
    selectBus("");
    m.SetCategoryMute("SoundFX/DUCKING/ENV",true);
    m.SetCategoryMute("SoundFX/DUCKING/Loops",true);
    m.SetCategoryMute("No_Duck_VO",true);
    m.SetCategoryMute("master",false);
    m.SetCategoryVolume("master",.05f);
    // Camera:SaveSettings returned this focus and zoom at every PC cue.
    // Refresh the real camera basis and translate from the default focus.
    CameraImpl camera(1024,1024);
    const auto focus=close?gpg::Vector3{8.500061f,22.062822f,8.5000305f}:
                           gpg::Vector3{669.5f,18.72452f,345.5f};
    camera.distance=close?23.999998f:60.000011f;
    camera.SetAngles(3.1415927f,1.5707964f);
    camera.SetFov(3.1415927f/3);
    camera.RefreshView(false);
    auto& view=camera.View();
    auto& row=view.inverseView.row;
    auto eye=view.pose.position+(focus-camera.Focus());
    gpg::Vector3 velocity{},up{row[1][0],row[1][1],row[1][2]},forward{-row[2][0],-row[2][1],-row[2][2]};
    m.SetListener(&eye,&velocity,&forward,&up);
    std::printf("SC2EAR %.8g %.8g %.8g dir %.7g %.7g %.7g up %.7g %.7g %.7g\n",eye.x,eye.y,eye.z,forward.x,forward.y,forward.z,up.x,up.y,up.z);
    auto begin=qpc(),last=begin;
    auto advance=[&](int tick) {
        const long long deadline=begin+tick*1000000LL;
        while (qpc()<deadline) {
            auto at=qpc();
            PlayerAudio::Pump("test",float((at-last)*1.e-7));
            last=at;
            std::this_thread::sleep_for(std::chrono::milliseconds(3));
        }
    };
    advance(8);
    mark("READY",8);
    for(auto& c:cues) {
        advance(c.tick);
        selectBus(c.bus);
        SoundHandle handle;
        if(!m.GetEvent(c.name,handle) || !handle.event) throw std::runtime_error(c.label);
        handle.Start();
        mark("PLAY",c.tick,&c);
        advance(c.tick+c.length);
        handle.Stop(true);
        selectBus("");
        mark("STOP",c.tick+c.length);
    }
    advance(203);
    m.SetCategoryVolume("master",0);
    mark("END",203);
    advance(208);
    return 0;
} catch(const std::exception& e) {
    std::fprintf(stderr,"Sound test failed %s\n",e.what());
    return 1;
}
