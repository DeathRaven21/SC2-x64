#pragma once
#include <cstdint>

namespace gpg { struct Vector3; }

namespace Moho::audio {

// Borrowed mixer objects are valid until the host releases the event system.
struct Category {
    virtual ~Category()=default;
    virtual const char* Name() const=0;
    virtual bool Volume(float&)=0;
    virtual void SetVolume(float)=0;
    virtual void Mute(bool)=0;
    virtual void StopAll()=0;
};

struct Prompt {
    virtual ~Prompt()=default;
    virtual void Begin()=0;
    virtual void End()=0;
};

struct Music {
    virtual ~Music()=default;
    virtual bool FindCue(const char*,int& id)=0;
    virtual Prompt* Prepare(int id)=0;
    virtual bool FindParameter(const char*,int& id)=0;
    virtual void SetParameter(int id,float value)=0;
};

// POD layout of the 0x7c-byte reverb preset at SoundManager +0x94.
struct Reverb {
    int instance,environment;
    float size,diffusion;
    int room,roomHF,roomLF;
    float decay,decayHF,decayLF;
    int reflections;
    float reflectionsDelay,reflectionsPan[3];
    int reverb;
    float reverbDelay,reverbPan[3];
    float echoTime,echoDepth,modulationTime,modulationDepth;
    float airAbsorptionHF,hfReference,lfReference,rolloff,diffusion3D,density;
    unsigned flags;
};
static_assert(sizeof(Reverb)==0x7c);

inline constexpr Reverb ReverbOff{
    0,-1,7.5f,1,-10000,-10000,0,1,1,1,-2602,0.007f,{},200,0.011f,{},
    0.25f,0,0.25f,0,-5,5000,250,0,0,0,0x33f
};

struct Host;
struct Processor;
struct Event;
struct Mixer {
    virtual ~Mixer()=default;
    virtual Category* FindCategory(const char*)=0;
    virtual int CategoryCount()=0;
    virtual Category* GetCategory(int)=0;
    virtual Music* GetMusic()=0;
    virtual bool FindReverb(const char*,Reverb&)=0;
    virtual void SetReverb(const Reverb&)=0;
    virtual int GetEvent(const char*,unsigned,Event*& result) { result=nullptr; return 1; }
    virtual void SetListener(int,const gpg::Vector3*,const gpg::Vector3*,
                             const gpg::Vector3*,const gpg::Vector3*) {}
    virtual void Update() {}
    virtual void Profile() {}
    virtual int ChannelsPlaying() { return 0; }
};

struct Settings {
    bool logEvents=false,logOverride=false,enforceVOLimit=true;
    bool disabled=false,verbose=false;
    float duckFadeTime=0.2f;
    bool eventDelay=true;
    static Settings& Get();
};

} // namespace Moho::audio
