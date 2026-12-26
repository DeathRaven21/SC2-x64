#pragma once
#include "AudioFiles.h"
#include "AudioMixer.h"

namespace Moho {
class SoundManager;
namespace audio {

struct Group {
    virtual ~Group()=default;
    virtual bool Preload()=0;
    virtual void Unload(bool force)=0;
};
struct Project {
    virtual ~Project()=default;
    virtual int GroupCount()=0;
    virtual Group* GroupAt(int)=0;
};
struct Processor {
    virtual ~Processor()=default;
    virtual void Describe(unsigned parameter)=0;
    virtual void Set(unsigned parameter,float value)=0;
};

// Hosts only need to distinguish game projects from user projects.
enum class ProjectSource { Game, User };

// One host manages a single mixer and its device. Every returned pointer
// is borrowed until Release. Release must finish outstanding callbacks.
// File and allocation hooks use the typed operations in AudioFiles.h.
struct Host {
    virtual ~Host()=default;
    virtual void InstallMemory(const Memory&)=0;
    virtual bool Create(Mixer*&)=0;
    virtual unsigned Version()=0;
    virtual void Release()=0;
    virtual bool DriverCount(int&)=0;
    virtual bool DriverCaps(unsigned& flags,int& speakerMode)=0;
    virtual bool SetSpeakerMode(int)=0;
    virtual bool InstallFiles(const Files&,int blockSize)=0;
    virtual bool StreamBuffer(unsigned size,unsigned unit)=0;
    virtual bool DSPBuffer(unsigned size,int count)=0;
    virtual bool DriverName(char* name,unsigned capacity)=0;
    virtual bool SoftwareFormat(int rate,int format,int channels,int inputs,int resampler)=0;
    virtual bool Init(int channels,unsigned flags)=0;
    virtual bool StartProfiling()=0;
    virtual void StopProfiling()=0;

    virtual bool LoadProject(const char* path,ProjectSource source,unsigned flags)=0;
    virtual int ProjectCount()=0;
    virtual Project* ProjectAt(int)=0;
    virtual Group* FindGroup(const char*)=0;
    virtual bool HasChannelGroup(Category&)=0;
    virtual Processor* CreateDuck(const char* name,unsigned version,int channels,SoundManager&)=0;
    virtual Processor* CreateProcessor(int type)=0;
    virtual bool Attach(Processor&,Category* category)=0;

    virtual CVirtualFileSystem* FileSystem() { return DISK_GetFileSystem(); }
    virtual void Preload(const char* path) { DISK_Preload(path); }
    virtual void Evict(const char* path) { DISK_Evict(path); }
    virtual MemoryUsage Usage() { return {}; }
    Files files;
    Memory memory;
};

} // namespace audio
} // namespace Moho
