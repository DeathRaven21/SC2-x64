#pragma once
#include "AudioMixer.h"
#include "gpg/Geometry.h"
#include <memory>
#include <string>

namespace Moho {

namespace audio {
struct Parameter {
    virtual ~Parameter()=default;
    virtual void Set(float)=0;
    virtual void Reset()=0;
};

// The mixer owns the events, parameter interfaces and category interfaces.
// Completion callbacks carry the duck ID installed on the individual event.
struct Event {
    using Callback=void(*)(Event*,unsigned type,unsigned id);
    virtual ~Event()=default;
    // Device middleware owns borrowed event objects. The native mixer can
    // instead retain each completed object only while a handle still exists.
    virtual std::shared_ptr<Event> Retain() { return {}; }
    virtual unsigned State() const=0;
    virtual Category* GetCategory()=0;
    virtual bool IntProperty(const char*,int&)=0;
    virtual bool FloatProperty(const char*,float&)=0;
    virtual bool Priority(float&)=0;                                          // property 11
    virtual const char* NameProperty()=0;                                    // property 0
    virtual Parameter* GetParameter(const char*)=0;
    virtual Parameter* GetParameter(int index)=0;
    virtual int ParameterCount()=0;
    virtual void SetCallback(Callback,unsigned id)=0;
    virtual void SetVolume(float)=0;
    virtual void Start()=0;
    virtual void Stop(bool immediate)=0;
    virtual void SetPosition(const gpg::Vector3&)=0;
    virtual void GetPosition(gpg::Vector3& position,gpg::Vector3& velocity)=0;
    virtual const char* Name()=0;
};
} // namespace audio

struct SoundHandle {
    audio::Event* event=nullptr;                                             // 0x5126a0
    std::string name;
    std::shared_ptr<audio::Event> owner{};
    bool IsPlaying() const;                                                 // 0x5126c0
    void SetPosition(const gpg::Vector3&);                                   // 0x5126e0
    void SetParameter(const std::string&,float);                             // 0x512700
    float Property(const std::string&) const;                                // 0x512750
    void Start();                                                           // 0x5127a0
    void Replay();                                                          // 0x5128e0
    void Stop(bool immediate);                                              // 0x512920
    void ResetParameters();                                                 // 0x512940
};

struct SoundLabel {                                                         // 0x50f4f0
    gpg::Vector3 position;
    std::string text;
    int lifetime, color;
};
} // namespace Moho
