// Device-free check for the installed PC event runtime. It never writes
// audio data. Run from a private copy of the game's bin directory.
#include "../src/moho/PCProjectPlayback.h"
#include "../src/moho/EventMixer.h"
#include "../src/moho/SoundManager.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <filesystem>
#include <thread>
#include <chrono>
#include <string>

namespace {
using namespace Moho;
using namespace Moho::audio;
constexpr char click[]="SC2/SC2/Interface/Frontend/snd_UI_PC_Frontend_Select";
constexpr char construction[]="SC2/SC2/Buildings/CYBRAN/UCB0001/snd_UCB0001_landfactory_Construct_Loop";
constexpr char theme[]="SC2/MUSIC/Main_Menu";
constexpr char computer[]="SC2/VOC/COMPUTER/VOC_SC2_COMPUTER";
void require(bool condition,const char* message) {
    if (!condition) throw std::runtime_error(message);
}
struct Levels {
    float left=0,right=0;
    unsigned nonzero=0,different=0;
    void add(float l,float r) {
        require(std::isfinite(l) && std::isfinite(r) && std::abs(l)<=1 && std::abs(r)<=1,"sample range");
        left=std::max(left,std::abs(l));
        right=std::max(right,std::abs(r));
        if (std::abs(l)>1e-5f || std::abs(r)>1e-5f) ++nonzero;
        if (std::abs(l-r)>1e-5f) ++different;
    }
    void report(const char* label) const {
        std::printf("%s audible %u stereo %u peaks %.7f %.7f\n",label,nonzero,different,left,right);
    }
};
struct Check {
    EventMixer mixer;
    SoundManager& manager=SoundManager::Get();

    Levels play(unsigned blocks,const char* label) {
        Levels level;
        std::array<float,1024> stereo;
        for (unsigned n=0;n<blocks;++n) {
            const auto frames=mixer.Render(stereo.data(),512);
            require(frames==512 && !mixer.Stats().readErrors,"event rendering");
            for (unsigned i=0;i<frames;++i) level.add(stereo[2*i],stereo[2*i+1]);
            if (n%8==0) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        if (label) level.report(label);
        return level;
    }
    SoundHandle start(const char* name) {
        SoundHandle handle;
        require(manager.GetEvent(name,handle) && handle.event,name);
        handle.Start();
        require(handle.IsPlaying(),"event start");
        return handle;
    }
    void surround(unsigned speakers) {
        std::string error;
        auto bin=std::filesystem::current_path();
        auto player=OpenPCPlayback(bin,error,speakers);
        if (!player) throw std::runtime_error(error);
        require(player->Speakers()==speakers,"PC speaker fallback");
        if (!mixer.OpenProjects(bin.parent_path()/"sounds/win/fmod",std::move(player)) || !mixer.Connect())
            throw std::runtime_error(mixer.Error());
        require(mixer.Speakers()==speakers,"connected layout");
        gpg::Vector3 forward{0,0,-1},up{0,1,0};
        mixer.SetListener(0,nullptr,nullptr,&forward,&up);
        auto motor=start(construction);
        motor.SetParameter("SCREENPOS",1);
        std::array<float,512*8> data;
        const unsigned masks[]={speakers==8?0x80u:0x22u,speakers==8?0x40u:0x11u,
                                0x4,0x30,0x1,0x2,0x10,0x20};
        unsigned direction=0;
        for (auto point:std::array<gpg::Vector3,8>{{
                {1,0,0},{-1,0,0},{0,0,-1},{0,0,1},
                {-1,0,-1},{1,0,-1},{-1,0,1},{1,0,1}}}) {
            motor.SetPosition(point);
            std::array<double,8> power{};
            for (unsigned n=0;n<36;++n) {
                require(mixer.RenderInterleaved(data.data(),512,speakers)==512 && !mixer.Stats().readErrors,
                        "render surround");
                if (n<12) continue;
                for (unsigned i=0;i<512*speakers;++i) {
                    require(std::isfinite(data[i]) && std::abs(data[i])<=1,"surround sample bounds");
                    power[i%speakers]+=data[i]*data[i];
                }
            }
            unsigned active=0;
            for(unsigned ch=0;ch<speakers;++ch) if (power[ch]>1.e-5) active|=1u<<ch;
            require(active==masks[direction++],"incorrect 3D speaker routing");
        }
        std::printf("PC %u speakers, eight source directions passed\n",speakers);
        motor.Stop(true);
        mixer.Disconnect();
    }
    void run() {
        std::string error;
        const auto bin=std::filesystem::current_path();
        auto player=OpenPCPlayback(bin,error);
        if (!player) throw std::runtime_error(error);
        if (!mixer.OpenProjects(bin.parent_path()/"sounds/win/fmod",std::move(player)) || !mixer.Connect())
            throw std::runtime_error(mixer.Error());
        auto totals=mixer.Stats();
        std::printf("Catalog %u projects %u events %u banks %u categories\n",
                    totals.projects,totals.events,totals.banks,mixer.CategoryCount());
        require(totals.events==2730 && totals.banks==9 && totals.projects==2,"project counts");
        manager.chanceRandom=[] { return 0; };
        require(play(4,"initial").nonzero==0,"initial silence");
        manager.SetAmbientReverb("Main_Menu");
        play(1,nullptr);
        manager.EnableReverb(false);
        {
            auto sound=start(click);
            auto samples=play(32,"menu");
            require(!sound.IsPlaying() && samples.nonzero && !samples.different && samples.left>0 && samples.right>0,"centered menu sound");
            sound.Replay();
            play(3,nullptr);
            sound.Stop(true);
            play(4,nullptr);
            require(!play(10,"stopped").nonzero,"stopped click");
        }
        {
            auto voice=start(computer);
            require(manager.ducks.size()==1,"VO start");
            require(play(12,"computer").nonzero>0,"computer voice");
            std::array<float,128> split{};
            mixer.Render(split.data(),64);
            manager.SetCategoryVolume("master",0);
            mixer.Render(split.data(),64);
            for (auto sample:split) require(sample==0,"zero master on partial block");
            play(4,nullptr);
            manager.SetCategoryVolume("master",1);
            manager.SetCategoryMute("master",true);
            play(4,nullptr);
            auto muted=play(12,"muted");
            manager.SetCategoryMute("master",false);
            play(5,nullptr);
            auto back=play(56,"unmuted");
            play(96,"computer tail");
            require(!muted.nonzero && back.nonzero && !voice.IsPlaying() && manager.ducks.empty(),
                    "VO mute, unmute and completion");
        }
        {
            auto motor=start(construction);
            // The camera's forward direction is the negated third row of
            // its inverse view, as in CUserSoundManagerImpl::Update.
            gpg::Vector3 forward{0,0,-1},up{0,1,0};
            mixer.SetListener(0,nullptr,nullptr,&forward,&up);
            motor.SetPosition({1,0,0});
            motor.SetParameter("SCREENPOS",1);
            play(6,nullptr);
            auto right=play(48,"factory right");
            require(right.right>.001f && right.left<1e-5f,"right speaker");
            motor.SetPosition({-1,0,0});
            play(6,nullptr);
            auto left=play(48,"factory left");
            require(left.left>.001f && left.right<1e-5f,"left speaker");
            motor.SetPosition({0,0,2000});
            play(10,nullptr);
            require(!play(24,"factory far").nonzero,"distance falloff");
            motor.ResetParameters();
            play(420,"factory release");
            require(!motor.IsPlaying(),"release parameter");
        }
        {
            auto music=start(theme);
            auto song=play(190,"main music");
            require(song.nonzero && song.different && song.left>0 && song.right>0,"stereo music");
            manager.SetCategoryMute("music",true);
            play(16,nullptr);
            require(!play(20,"music muted").nonzero,"music mute");
            auto interface=start(click);
            require(play(30,"select over muted music").nonzero>0,"menu click over muted music");
            require(!interface.IsPlaying() && music.IsPlaying(),"separate categories");
            manager.SetCategoryMute("music",false);
            require(play(54,"resumed music").nonzero>0,"music unmute");
            mixer.FindCategory("music")->StopAll();
            play(16,nullptr);
            require(!music.IsPlaying() && !play(32,"stopped music").nonzero,"music category stop");
        }
        {
            auto conditional=start("SC2/MUSIC/MP/Conditional_Music");
            conditional.SetParameter("Battle_Level",1.f);
            require(play(48,"battle").nonzero && conditional.IsPlaying(),"battle parameter");
            conditional.SetParameter("Battle_Level",0.f);
            play(48,"battle end");
            manager.StopAllSounds();
        }
        play(4,nullptr);
        require(!play(28,"quiet").nonzero,"stop all");
        mixer.Update();
        const auto done=mixer.Stats();
        std::printf("Summary starts %llu complete %llu retained %zu missing %llu errors %llu\n",
                    done.starts,done.completed,done.retained,done.missing,done.readErrors);
        require(done.starts==done.completed && !done.retained && !done.missing && !done.readErrors && !done.rejected,"shutdown");
        manager.chanceRandom={};
        mixer.Disconnect();
    }
};
} // namespace
int main() {
    try {
        Check{}.run();
        Check{}.surround(6);
        Check{}.surround(8);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"Stock audio check failed %s\n",error.what());
        return 1;
    }
}
