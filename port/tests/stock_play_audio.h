#pragma once
#include "stock_skirmish_native.h"
#include "../src/moho/EventMixer.h"
#ifdef SC2_PC_AUDIO
#include "../src/moho/PCProjectPlayback.h"
#ifdef SC2_PC_AUDIO_SHA256
#include "../src/moho/VerifiedAudioFile.h"
#ifdef SC2_PC_AUDIO_EMBEDDED
#include "../src/moho/StockAudioPackage.h"
const std::filesystem::path& PreviewProfile();
#endif
#endif
#include <cwchar>
#endif
#include "../src/moho/GameTime.h"
#include "../src/moho/LuaTask.h"
#include "../src/moho/MovieCodec.h"
#include "../src/moho/SharedRandom.h"
#include "../src/moho/SoundLua.h"
#include "../src/moho/SoundManager.h"
#include "../src/moho/UserSound.h"
#include "../src/moho/XAudioOutput.h"
#include "../src/moho/ProjectStream.h"
#include <atomic>
#include <chrono>
#include <thread>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <vector>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace stockplay {
using namespace Moho;

// This lifetime surrounds the title, every match and all movie workers.
// The simulation never opens a device or reads a bank. Only the live PC
// project renderer needs a separate device thread. All game event handles,
// callbacks and the offline checks stay on the calling thread.
class PlayerAudio {
    static inline PlayerAudio* current=nullptr;
    audio::EventMixer mixer;
    audio::XAudioOutput output;
    audio::ProjectStream* stream=nullptr; // owned by the mixer
    std::thread playback;
    std::atomic<bool> stopping{false},outputFailed{false};
    void JoinOutput() {
        stopping=true;
        if (playback.joinable()) playback.join();
    }
    void UseDirectOutput() {
        JoinOutput();
        stream->ResumeDirect();
        stream=nullptr;
    }
    bool FeedProjects() {
        if (!mixer.PublishProjectControls() || outputFailed) return false;
        if (playback.joinable()) return true;
        static_assert(audio::ProjectFrame::frames==audio::XAudioOutput::BlockFrames);
        static_assert(audio::ProjectFrame::rate==audio::XAudioOutput::SampleRate);
        stopping=false;
        try {
            playback=std::thread([this] {
                try {
                    auto render=[this](float* out,unsigned n) { return stream->Render(out,n); };
                    while (!stopping) {
                        if (!output.Pump(render)) { outputFailed=true;return; }
                        // Each 512-frame device buffer lasts about 10.7 ms.
                        std::this_thread::sleep_for(std::chrono::milliseconds(4));
                    }
                } catch (...) { outputFailed=true; }
            });
        } catch (const std::system_error&) {
            // The render loop can still drive the same project synchronously.
            std::fputs("Using synchronous audio output\n",stderr);
            UseDirectOutput();
        }
        return true;
    }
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
        if (stats.rejected)
            std::printf("PC event requests rejected %llu\n",static_cast<unsigned long long>(stats.rejected));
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
            const bool ok=stream?FeedProjects():output.Pump([this](float* data,unsigned count) {
                return mixer.RenderInterleaved(data,count,output.Speakers());
            });
            if (!ok) {
                if (stream) UseDirectOutput();
                std::fprintf(stderr,"Audio queue stopped %s\n",output.Error().c_str());
                output.Stop();
                device=false;
            }
        } else {
            // Use the same event lifetimes and mixer even after device loss.
            std::array<float,audio::XAudioOutput::MaxSpeakers*audio::XAudioOutput::BlockFrames> samples;
            auto speakers=mixer.Speakers();
            remainder+=double(elapsed)*audio::XAudioOutput::SampleRate;
            while (remainder>=1) {
                unsigned count=std::min(unsigned(remainder),audio::XAudioOutput::BlockFrames);
                mixer.RenderInterleaved(samples.data(),count,speakers);
                if (hidden) {
                    frames+=count;
                    for (unsigned i=0;i<count;++i) {
                        const auto* first=samples.data()+i*speakers;
                        audible+=std::any_of(first,first+speakers,[](float v){return v!=0;});
                    }
                }
                remainder-=count;
            }
        }
        if (!warned && mixer.Stats().readErrors) {
            warned=true;
            Failed("Audio event rendering");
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
            auto plain=[&](const fs::path& banks,const char* label) {
                std::error_code ec;
                if (!fs::is_directory(banks,ec)) return false;
                if (!mixer.Open(events,banks,true)) {
                    std::printf("Player audio skipped %s (%s)\n",label,mixer.Error().c_str());
                    return false;
                }
                std::printf("Player audio source %s\n",label);
                return true;
            };
            bool opened=false;
#ifdef SC2_PC_AUDIO
            const wchar_t* mode=_wgetenv(L"SC2_USE_STOCK_AUDIO");
            const bool requireStock=mode && !std::wcscmp(mode,L"1");
            auto stock=[&](std::string& error) {
                const auto bin=root/"bin";
                const audio::StockAudioPackage* package=nullptr;
#ifdef SC2_PC_AUDIO_EMBEDDED
                audio::StockAudioPackage bundled(PreviewProfile(),SC2_PC_AUDIO_BYTES,SC2_PC_AUDIO_SHA256);
                std::printf("Player audio helper profile Audio-%.16s/SC2-StockAudio32.exe\n",SC2_PC_AUDIO_SHA256);
                if (!bundled.Open(error)) return false;
                package=&bundled;
#elif defined(SC2_PC_AUDIO_SHA256)
                // The standalone probes keep their matching helper in bin.
                audio::VerifiedAudioFile verified;
                const auto helper=bin/"SC2-StockAudio32.exe";
                if (!verified.check(helper.c_str(),SC2_PC_AUDIO_BYTES,SC2_PC_AUDIO_SHA256)) {
                    error="Missing or mismatched SC2-StockAudio32.exe. Extract both EXEs from the same ZIP.";
                    return false;
                }
#endif
                // Query the same master that will consume the returned frames.
                // Offline checks always request stereo, even on surround PCs.
                using Buffering=audio::XAudioOutput::Buffering;
                if (!hidden && !output.Open(Buffering::PCSpeakers) && !output.Open(Buffering::PCEvents)) {
                    error=output.Error();
                    return false;
                }
                auto host=audio::OpenPCPlayback(bin,error,output.Speakers(),package);
                if (!host) { output.Close();return false; }
                if (host->Speakers()!=output.Speakers()) {
                    output.Close();
                    if (!output.Open(Buffering::PCEvents)) { error=output.Error();return false; }
                }
                audio::ProjectStream* live=nullptr;
                if (!hidden) {
                    auto bridge=std::make_unique<audio::ProjectStream>(std::move(host));
                    live=bridge.get();
                    host=std::move(bridge);
                }
                if (!mixer.OpenProjects(events,std::move(host))) {
                    error=mixer.Error();
                    output.Close();
                    return false;
                }
                stream=live;
                device=!hidden;
                std::puts("Player audio source stock PC projects");
                std::printf("Player audio layout %u speakers\n",mixer.Speakers());
                return true;
            };
            if (requireStock) {
                std::string error;
                if (!stock(error)) { Failed(error);return; }
                opened=true;
            }
#endif
            // Respect existing optional bank folders. A clean installation
            // goes straight to the verified, locally installed PC projects.
            opened=opened || plain(root/"sounds"/"fsb","sounds/fsb") ||
                             plain(root/"sound"/"fsb","sound/fsb");
#if defined(SC2_PC_AUDIO) && defined(SC2_PC_AUDIO_SHA256)
            if (!opened && (!mode || !*mode)) {
                std::string error;
                opened=stock(error);
                if (!opened) std::printf("Player audio skipped stock PC projects (%s)\n",error.c_str());
            }
#endif
            if (!opened && !plain(events,"sounds/win/fmod")) {
                std::puts("Player audio off. Continuing without sound.");
                return;
            }
        }
        if (!hidden && !device) {
            using Buffering=audio::XAudioOutput::Buffering;
            if (!output.Open(Buffering::PCSpeakers) && !output.Open(Buffering::PCEvents)) {
                Failed(output.Error());return;
            }
            if (!mixer.SetNativeSpeakers(output.Speakers())) {
                output.Close();Failed("Unsupported native speaker configuration");return;
            }
            std::printf("Player audio layout %u speakers\n",mixer.Speakers());
        }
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
        JoinOutput();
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

    static void Minimized(bool value) {
        if (!current) return;
        // The PC toggles the Master category (0x512090), keeping the
        // player's volume and the positions of playing events intact.
        SoundManager::Get().MuteMaster(value);
        // The window can go directly to WaitMessage. Publish the change
        // before waiting or the project thread will keep the old mix.
        if (current->stream) {
            current->stream->PreserveMuteTail(value);
            if (!current->mixer.PublishProjectControls()) current->outputFailed=true;
        }
    }

    // Observe actual event lookups from the window test, without playing
    // extra sounds or changing the simulation clock.
    class CueCheck {
        std::string prefix;
        SoundManager& manager=SoundManager::Get();
        std::function<void(const char*)> previous;
        bool logging=false;
        unsigned long long start=0;
        std::vector<std::string> observed;
    public:
        explicit CueCheck(const char* filter):prefix(std::string("getEvent(\"")+filter) {
            if (!current || !current->hidden) return;
            logging=manager.settings.logEvents;
            previous=std::move(manager.log);
            start=current->mixer.Stats().starts;
            manager.log=[this](const char* line) {
                if (auto* first=std::strstr(line,prefix.c_str())) {
                    first+=prefix.size();
                    if (auto* end=std::strchr(first,'"')) observed.emplace_back(first,end);
                }
                if (previous) previous(line);
            };
            manager.settings.logEvents=true;
        }
        CueCheck(const CueCheck&)=delete;
        CueCheck& operator=(const CueCheck&)=delete;
        ~CueCheck() {
            if (!current || !current->hidden) return;
            manager.settings.logEvents=logging;
            manager.log=std::move(previous);
        }
        void Research() const {
            if (!current || !current->hidden) return;
            std::vector<std::string> sequence{"window_open"};
            for (int i=0;i<5;++i)
                sequence.insert(sequence.end(),{"Rollover","Category_Select","Category_Select"});
            sequence.insert(sequence.end(),{"Rollover","window_close","window_open","window_close",
                "window_open","Rollover","Buy_Failure","Rollover","Buy_Unit","Buy_Failure",
                "Rollover","Buy_Unit","window_close"});
            Verify("Research",sequence);
        }
        void Selection() const {
            if (!current || !current->hidden) return;
            std::vector<std::string> clicks;
            for (auto& name:observed)
                if (name=="Click" || name=="deselection_Click") clicks.push_back(name);
            if (clicks!=std::vector<std::string>{"Click","deselection_Click"})
                throw std::runtime_error("Selection bar cues did not match left and right clicks");
            Verify("Selection",observed);
        }
    private:
        void Verify(const char* control,const std::vector<std::string>& sequence) const {
            auto starts=current->mixer.Stats().starts-start;
            std::printf("%s audio %zu requests %llu mixer starts during check",control,observed.size(),
                        static_cast<unsigned long long>(starts));
            for (auto& cue:observed) std::printf(" %s",cue.c_str());
            std::puts("");
            if (observed!=sequence || starts<observed.size())
                throw std::runtime_error(std::string(control)+" sounds did not match the PC controls");
        }
    };
    static void Pump(const char* source,float seconds) {
        if (current) current->Run(source,seconds);
    }
    static void BindMovie(MovieRuntime& runtime) {
        if (current && current->movies)
            runtime.audio=[player=current] { return MovieXAudio::Create(player->output.Movies()); };
    }
    // Compare named requests with the PC UI probe. Both sides resolve
    // event names from the installed unit definitions. No output device.
    static void CombatCheck(lua_State* L) {
        auto* audio=current;
        if (!audio || !audio->hidden || audio->device)
            throw std::runtime_error("Combat check needs the offline mixer");
        auto before=audio->mixer.Stats();
        lua_pushcfunction(L,[](lua_State* vm) {
            std::printf("SC2MIX %s\n",luaL_checkstring(vm,1));
            return 0;
        });
        lua_setglobal(L,"RecordCombatAudio");
        stockskirmish::Script(L,R"lua(
local record=RecordCombatAudio
RecordCombatAudio=nil
-- UI seconds include the render interpolation fraction, even during OnSync.
record("TICK "..tostring(GameTick()))
SetVolume("master",0)
assert(GetVolume("master")==0)
record("MUTE 0")
local function play(key,path)
    assert(type(path)=="string" and path~="",key)
    local handle=PlaySound(path)
    record("PLAY "..key.." "..tostring(handle~=nil).." "..path)
    assert(handle,key)
    return handle
end
-- The registered blueprint stores references to weapons. Read the original
-- definitions in a private environment to find their inline audio events.
local function definition(id)
    local unit
    doscript(GetUnitBlueprintByName(id).Source,{UnitBlueprint=function(bp) unit=bp end})
    return assert(unit)
end
local commander=definition("uul0001")
local tank=definition("uul0101")
play("select",commander.Audio.UISelection)
play("move",commander.Audio.StartMove)
play("step",commander.Audio.FootFallGeneric)
play("halt",commander.Audio.StopMove)
play("commander",commander.Weapons[1].Audio.Fire)
local tracks=play("track",tank.Audio.AmbientMove)
play("tank",tank.Weapons[1].Audio.RackSalvoBeginFire)
play("blast",tank.Audio.Killed)
play("destroy",commander.Audio.Killed)
StopSound(tracks,true)
record("STOP track")
record("END")
)lua");
        auto started=audio->mixer.Stats().starts-before.starts;
        std::printf("Combat audio starts %llu\n",static_cast<unsigned long long>(started));
        Pump("muted",.1f);
        if (audio->audible) throw std::runtime_error("Muted audio reached the offline buffer");
        stockskirmish::Script(L,"SetVolume('master',1)");
        for (int i=0;i<10;++i) Pump("audible",.1f);
        auto end=audio->mixer.Stats();
        if (started!=9 || !audio->audible || end.readErrors || end.missing)
            throw std::runtime_error("Combat audio check failed");
    }
    static void EndSession() {
        if (!current) return;
        current->JoinOutput();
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
