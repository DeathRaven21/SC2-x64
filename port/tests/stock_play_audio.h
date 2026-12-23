#pragma once
#include "stock_skirmish_native.h"
#include "../src/moho/EventMixer.h"
#include "../src/moho/GameTime.h"
#include "../src/moho/LuaTask.h"
#include "../src/moho/MovieCodec.h"
#include "../src/moho/SharedRandom.h"
#include "../src/moho/SoundLua.h"
#include "../src/moho/SoundManager.h"
#include "../src/moho/UserSound.h"
#include "../src/moho/XAudioOutput.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <optional>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace stockplay {
using namespace Moho;

// This lifetime surrounds the title, every match and all movie workers.
// The simulation never opens a device or reads a bank. The window thread
// drives both the real queue and the private device-free checks.
class PlayerAudio {
    static inline PlayerAudio* current=nullptr;
    audio::EventMixer mixer;
    audio::XAudioOutput output;
    SharedRandom random{1550000000,1979};
    bool hidden=false,device=false,movies=false;
    double remainder=0;
    unsigned long long frames=0,audible=0;
    const char* scene="";
    bool warned=false;

    void Failed(const std::string& message) {
        if (hidden) throw std::runtime_error("Audio setup failed "+message);
        std::fprintf(stderr,"Audio unavailable %s\n",message.c_str());
    }
    void Report() const {
        if (!hidden || !*scene) return;
        auto stats=mixer.Stats();
        std::printf("Player audio %s frames %llu signal %llu active %d starts %llu missing %llu errors %llu\n",
                    scene,frames,audible,SoundManager::Get().system->ChannelsPlaying(),
                    static_cast<unsigned long long>(stats.starts),static_cast<unsigned long long>(stats.missing),
                    static_cast<unsigned long long>(stats.readErrors));
    }
    void Run(const char* source,float elapsed) {
        if (std::strcmp(scene,source)) {
            Report();
            scene=source;
            frames=audible=0;
        }
        if (!std::isfinite(elapsed)) return;
        elapsed=std::clamp(elapsed,0.f,.25f);
        SoundManager::Get().Update(elapsed);
        if (device) {
            if (!output.Pump([this](float* data,unsigned count) { return mixer.Render(data,count); })) {
                std::fprintf(stderr,"Audio queue stopped %s\n",output.Error().c_str());
                output.Stop();
                device=false;
            }
        } else {
            // Use the same event lifetimes and mixer even after device loss.
            std::array<float,2*audio::XAudioOutput::BlockFrames> samples;
            remainder+=double(elapsed)*audio::XAudioOutput::SampleRate;
            while (remainder>=1) {
                unsigned count=std::min(unsigned(remainder),audio::XAudioOutput::BlockFrames);
                mixer.Render(samples.data(),count);
                if (hidden) {
                    frames+=count;
                    for (unsigned i=0;i<count;++i)
                        audible+=(samples[i*2]!=0 || samples[i*2+1]!=0);
                }
                remainder-=count;
            }
        }
        if (!warned && mixer.Stats().readErrors) {
            warned=true;
            Failed("PCM bank read");
        }
    }
public:
    PlayerAudio(const char* data,bool test):hidden(test) {
        namespace fs=std::filesystem;
        const auto root=fs::absolute(data).lexically_normal().parent_path();
        const auto events=root/"sounds"/"win"/"fmod";
        const wchar_t* directory=_wgetenv(L"SC2_PCM_BANKS");
        if (directory && *directory) {
            fs::path banks(directory);
            if (!banks.is_absolute()) { Failed("SC2_PCM_BANKS must be absolute");return; }
            if (!mixer.Open(events,banks,true)) { Failed(mixer.Error());return; }
            std::puts("Player audio source SC2_PCM_BANKS");
        } else {
            // The original FEV projects name every bank. Open all of them
            // from one source, keeping the installed game files untouched.
            auto open=[&](const fs::path& banks,const char* label) {
                std::error_code ec;
                if (!fs::is_directory(banks,ec)) return false;
                if (!mixer.Open(events,banks,true)) {
                    std::printf("Player audio skipped %s (%s)\n",label,mixer.Error().c_str());
                    return false;
                }
                std::printf("Player audio source %s\n",label);
                return true;
            };
            if (!open(root/"sounds"/"fsb","sounds/fsb") &&
                !open(root/"sound"/"fsb","sound/fsb") &&
                !open(events,"sounds/win/fmod")) {
                std::puts("Player audio off. Optional PCM16 FSB4 banks belong in sounds/fsb.");
                return;
            }
        }
        if (!hidden && !output.Open()) { Failed(output.Error());return; }
        if (!mixer.Connect()) { Failed(mixer.Error());return; }
        device=!hidden;
        if (device) movies=output.Movies().Acquire();
        auto& sound=SoundManager::Get();
        sound.random=&random;
        sound.chanceRandom=[this] { return int(random.Next()&0x7fffffffu); };
        current=this;
        std::printf("Player audio opened %s events %u banks %u\n",
                    test?"offline":"XAudio",mixer.Stats().events,mixer.Stats().banks);
    }
    ~PlayerAudio() {
        if (current!=this) return;
        Report();
        current=nullptr;
        auto& sound=SoundManager::Get();
        sound.random=nullptr;
        sound.chanceRandom={};
        mixer.Disconnect();
        if (movies) output.Movies().Release();
        output.Close();
    }
    PlayerAudio(const PlayerAudio&)=delete;
    PlayerAudio& operator=(const PlayerAudio&)=delete;

    static bool Enabled() { return current!=nullptr; }
    static void Pump(const char* source,float seconds) {
        if (current) current->Run(source,seconds);
    }
    static void BindMovie(MovieRuntime& runtime) {
        if (current && current->movies)
            runtime.audio=[player=current] { return MovieXAudio::Create(player->output.Movies()); };
    }
    static void EndSession() {
        if (!current) return;
        current->Report();
        current->scene="";
        SoundManager::Get().StopAllSounds();
        current->mixer.Update();
        if (current->device) current->output.Stop();
    }
    static void Play(const char* path) {
        if (current && path && *path) CUserSoundManagerImpl::Get().Play(path);
    }
};

// Title options and skirmishes each own their script tasks. Campaigns
// already use the shipped userInit script and their own user task stage.
struct AudioScripts {
    // Options can still preview and store values without an output device.
    // Native playback returns nil when no mixer is attached.
    SoundLuaBindings bindings;
    CTaskStage tasks;

    explicit AudioScripts(LuaInitGroups& groups):bindings(groups) {}
    void Install(lua_State* L,bool title,bool test) {
        CLuaTask::Register(L,tasks);
        if (title) {
            lua_pushcfunction(L,[](lua_State* vm) {
                lua_pushnumber(vm,float(GameSeconds()));
                return 1;
            });
            lua_setglobal(L,"CurrentTime");
        }
        stockskirmish::Script(L,R"lua(
            WaitFrames=coroutine.yield
            function WaitSeconds(seconds)
                local target=CurrentTime()+seconds
                repeat WaitFrames(1) until CurrentTime()>=target
            end
        )lua");
        if (!title && test)
            stockskirmish::Script(L,"function CurrentTime() return GetGameTimeSeconds() end");
    }
    void Tick() { tasks.Tick(); }
};
} // namespace stockplay
