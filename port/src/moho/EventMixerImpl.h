#pragma once
#include "EventMixer.h"
#include "AudioEvent.h"
#include "AudioProject.h"
#include "WaveVoice.h"
#include "ProjectPlayback.h"
#include <atomic>
#include <deque>
#include <list>
#include <map>
#include <random>

namespace Moho::audio {
struct EventMixer::Data : std::enable_shared_from_this<EventMixer::Data> {
    struct Bus final : Category {
        Data& owner;
        std::string name,path;
        Bus* parent;
        float volume;
        bool mute=false;
        Bus(Data& d,const CategoryInfo& info,Bus* p)
            :owner(d),name(info.name),path(info.path),parent(p),volume(info.volume) {}
        const char* Name() const override { return name.c_str(); }
        bool Volume(float& value) override { value=volume;return true; }
        void SetVolume(float) override;
        void Mute(bool value) override { mute=value; }
        void StopAll() override;
        bool Contains(const Bus* child) const;
        float Gain() const;
    };

    struct Control final : Parameter {
        const ParameterInfo& info;
        float normalized;
        bool released=false;
        uint32_t revision=0;
        bool reset=false;
        float value=0;
        explicit Control(const ParameterInfo& p);
        void Set(float value) override;
        void Reset() override;
        void Advance(float seconds);
    };
    struct Track {
        const LayerInfo& layer;
        const RegionInfo& region;
        WaveVoice voice;
        bool inside=false;
        float gain=0;
        Track(const LayerInfo& l,const RegionInfo& r):layer(l),region(r) {}
    };
    struct Instance final : Event,std::enable_shared_from_this<Instance> {
        Data& owner;
        const AudioProject& project;
        const EventInfo& info;
        Bus& bus;
        std::vector<Control> controls;
        std::vector<Track> tracks;
        Callback complete=nullptr,next=nullptr;
        unsigned id=0,nextId=0;
        uint32_t playbackId=0;
        bool playing=false,located=false;
        WaveVoice::Fade fade;
        float volume=1,levelScale=1;
        double rate=1;
        gpg::Vector3 position{};

        Instance(Data&,const AudioProject&,const EventInfo&,Bus&);
        std::shared_ptr<Event> Retain() override;
        unsigned State() const override { return playing?17u:1u; }
        Category* GetCategory() override { return &bus; }
        bool IntProperty(const char*,int&) override;
        bool FloatProperty(const char*,float&) override;
        bool Priority(float& value) override { value=float(info.priority);return true; }
        const char* NameProperty() override { return info.name.c_str(); }
        const char* Name() override { return info.name.c_str(); }
        Parameter* GetParameter(const char*) override;
        Parameter* GetParameter(int) override;
        int ParameterCount() override { return int(controls.size()); }
        void SetCallback(Callback,unsigned) override;
        void SetVolume(float) override;
        void Start() override;
        void Stop(bool) override;
        void SetPosition(const gpg::Vector3& p) override { position=p;located=true; }
        void GetPosition(gpg::Vector3& p,gpg::Vector3& velocity) override { p=position;velocity={}; }
        void Mix(float* out,unsigned frames,unsigned& channels);
        void Enter(Track&);
        WaveVoice::Route Spatial(float& volumeScale);
        float Level(const LayerInfo&) const;
    };

    static constexpr unsigned channelLimit=ProjectFrame::voices;
    std::unique_ptr<ProjectPlayback> playback;
    bool failed=false;
    uint32_t nextPlaybackId=0,buffered=0,playingChannels=0,outputSpeakers=2;
    bool SubmitBlock(bool stageOnly=false);
    unsigned RenderProjects(float*,unsigned);
    Statistics stats;
    std::deque<AudioProject> projects;
    std::map<std::string,AudioBank> banks;
    std::deque<Bus> buses;
    std::map<std::string,Bus*> categories;
    std::list<std::shared_ptr<Instance>> instances;
    // Variation must not advance either the simulation or graphics RNG.
    std::mt19937 variants{1979};
    // Keep independent of both waveform selection and the simulation.
    uint32_t variationState=1;
    float Variation() {
        variationState=variationState*214013u+2531011u;
        return float((variationState>>16)&32767u)/32767.f;
    }
    gpg::Vector3 listener{},forward{0,0,-1},up{0,1,0};
    Reverb reverb=ReverbOff;
    Bus* duck=nullptr;
    // The engine supplies these live values only while attached. Standalone
    // rendering and destruction do not need the engine's sound manager.
    struct Connection {
        const std::atomic<float>& gain;
        const std::atomic<Event*>& voice;
        const float (&compressor)[4];
        void (*detach)(EventMixer&);
    };
    const Connection* connection=nullptr;

    static std::string Key(std::string text);
    bool Add(const std::filesystem::path& file,const std::filesystem::path& samples,std::string& error);
    Bus* Find(const std::string& path) const;
    void Collect();
    bool Admit(Instance&);
    const WaveInfo& Choose(const DefinitionInfo&);
};
} // namespace Moho::audio
