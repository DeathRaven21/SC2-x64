#include "SoundManager.h"
#include "AudioHost.h"
#include "CommandLine.h"
#include "gpg/Str.h"
#include <cstdlib>
#include <cstring>

namespace Moho {

bool SoundManager::Initialize(audio::Host& driver,const CommandLine& args) {
    if (system || args.Find("/nosound")) return system!=nullptr;
    host=&driver;
    profileAudio=args.Find("/profileaudio");
    noReverb=args.Find("/noreverb");
    driver.InstallMemory(driver.memory);
    if (args.Find("/verboseaudio")) {
        log("Audio: Verbose logging enabled");
        settings.verbose=true;
    }
    constexpr const char* line="----------------------------------------------------------------------";
    if (settings.verbose) {
        log(line);
        log(gpg::STR_Printf("-- Audio: Starting initializiation at [%f]",Timestamp()).c_str());
    }
    if (!driver.Create(system) || !system || !Configure(args)) {
        Shutdown();
        return false;
    }
    reverb=audio::ReverbOff;
    SetLOD(1);
    InitializeCompressor();
    if (profileMemory) PreloadEventData();
    else PreloadBanks();
    if (settings.verbose) {
        log(gpg::STR_Printf("-- Audio: Initialization complete at [%f].",Timestamp()).c_str());
        log(line);
    }
    return system!=nullptr;
}

bool SoundManager::Configure(const CommandLine& args) {
    const unsigned version=host->Version();
    if (settings.verbose) log(gpg::STR_Printf("-- FMOD version: %x",version).c_str());
    if (version<0x42603) {
        log(gpg::STR_Printf("FMOD::SoundManager::Init() failed: You are using an old version of FMOD %08x.  This program requires %08x\n",
                            version,0x42603u).c_str());
        return false;
    }
    int count=0,speakerMode=0;
    unsigned caps=0;
    if (!host->DriverCount(count) || !count || !host->DriverCaps(caps,speakerMode) ||
        !host->SetSpeakerMode(speakerMode) || !host->InstallFiles(host->files,-1)) return false;
    unsigned bytes=65536;
    std::vector<std::string> values;
    if (args.Find("/streambuffersize",1,&values)) {
        const unsigned shifted=unsigned(std::strtol(values.front().c_str(),nullptr,10))<<10;
        bytes=unsigned(int64_t(float(int32_t(shifted))));
    }
    if (!host->StreamBuffer(bytes,8)) return false;
    if ((caps&2) && !host->DSPBuffer(0x20000,8)) return false;
    char name[256]{};
    if (!host->DriverName(name,sizeof name)) return false;
    name[sizeof name-1]=0;
    // A SigmaTel device selects the safe format, but only the command
    // line option sets the persistent safeMode flag that suppresses DSPs.
    const bool requested=args.Find("/safemodeaudio");
    if (requested) safeMode=true;
    if (requested || std::strstr(name,"SigmaTel")) {
        log(gpg::STR_Printf("Safe mode audio initializing at LOD %d.",lod).c_str());
        if (!host->SoftwareFormat(48000,5,0,0,1)) return false;
    } else {
        const int rate=lod>1 ? 24000 : 48000;
        log(gpg::STR_Printf("Initializing audio at LOD %d, %d kHz.",lod,rate).c_str());
        if (!host->SoftwareFormat(rate,2,0,0,1)) return false;
    }
    if (!host->Init(100,profileAudio ? 0xa2 : 0x82)) {
        if (settings.verbose) log("-- Audio: Unsupported speaker mode.  Switching to stereo");
        if (!host->SetSpeakerMode(2) || !host->Init(100,0)) return false;
    }
    if (profileAudio) {
        if (!host->StartProfiling()) return false;
        if (settings.verbose) log("-- Audio: Audio profiling enabled");
    }
    return true;
}

bool SoundManager::AttachMixer(audio::Mixer& mixer) {
    if (system || host) return false;
    system=&mixer;
    reverb=audio::ReverbOff;
    banksLoaded=true;
    baseVolume.clear();
    for (const auto& v:pendingVolume) SetCategoryVolume(v.first,v.second);
    pendingVolume.clear();
    return true;
}

void SoundManager::Shutdown() {
    if (system) {
        if (host) host->Release();
        else StopAllSounds();
        system=nullptr;
        if (host && profileAudio) host->StopProfiling();
        // The old executable assumes shutdown is final. No borrowed pointer
        // may be reused after the host has released its mixer.
        waiting.clear();
        events.clear();
        voice=nullptr;
        prompt=nullptr;
        duckUnit=compressorUnit=nullptr;
        banksLoaded=false;
        musicCue=-1;
    }
    host=nullptr;
}

void SoundManager::InitializeDucking() {
    if (safeMode || !system || !host) return;
    auto* category=system->FindCategory("SoundFX/ducking");
    if (!category || !host->HasChannelGroup(*category)) return;
    duckUnit=host->CreateDuck("Duck Controller",1,0,*this);
    if (duckUnit && host->Attach(*duckUnit,category) && settings.verbose)
        log("-- Audio: Ducking controller initialized");
}

void SoundManager::SetCompressor(unsigned index,float value) {
    if (index>=4) return;
    compressor[index]=value;
    if (!compressorUnit) return;
    compressorUnit->Describe(index);
    compressorUnit->Set(index,value);
}

void SoundManager::InitializeCompressor() {
    if (safeMode || !system || !host) return;
    compressorUnit=host->CreateProcessor(0x11);
    if (!compressorUnit) return;
    for (unsigned i=0;i<4;++i) SetCompressor(i,compressor[i]);
    if (host->Attach(*compressorUnit,nullptr) && settings.verbose)
        log("-- Audio: system compressor initialized");
}

void SoundManager::UnloadEventData() {
    if (!system || safeMode || !host) return;
    const int count=host->ProjectCount();
    for (int i=0;i<count;++i) {
        auto* project=host->ProjectAt(i);
        if (!project) continue;
        const int groups=project->GroupCount();
        for (int j=0;j<groups;++j)
            if (auto* group=project->GroupAt(j)) group->Unload(true);
    }
}

void SoundManager::UnloadVoice() {
    if (system && !safeMode && host)
        if (auto* group=host->FindGroup("SC2/VOC")) group->Unload(true);
}

void SoundManager::PreloadBanks() {
    static constexpr const char* names[]{
        "SC2_AMB","SC2_AMB_Important","SC2_Final_Sounds","SC2_Final_Sounds_loops","WEAPONS"
    };
    for (const char* name:names)
        host->Preload(gpg::STR_Printf("/sounds/win/fmod/%s.fsb",name).c_str());
    for (const char* name:names)
        host->Evict(gpg::STR_Printf("/sounds/win/fmod/%s.fsb",name).c_str());
}

void SoundManager::PreloadEventData() {
    if (!system || !host) return;
    audio::Memory::Report("prior to PreloadEventData",host->Usage(),log);
    const int count=host->ProjectCount();
    for (int i=0;i<count;++i) {
        auto* project=host->ProjectAt(i);
        if (!project) continue;
        const int groups=project->GroupCount();
        for (int j=0;j<groups;++j) {
            auto* group=project->GroupAt(j);
            if (group && !group->Preload()) {
                Shutdown();
                return;
            }
        }
    }
    audio::Memory::Report("post PreloadEventData",host->Usage(),log);
    log(" FMOD memory report post-PreloadEventData : ");
}

bool SoundManager::LoadUserFEV() {
    if (!system || !host) return false;
    auto* fs=host->FileSystem();
    if (!fs) return false;
    for (const auto& path:fs->List("/sounds/mod","*.fev",true)) {
        auto resolved=fs->Resolve(path.c_str());
        if (host->LoadProject(resolved.c_str(),audio::ProjectSource::User,1)) {
            log(gpg::STR_Printf("FMOD::LoadUserFEV: Loaded file [%s]",resolved.c_str()).c_str());
            return true;
        }
    }
    return false;
}

bool SoundManager::LoadFEV() {
    if (!system || banksLoaded || !host) return false;
    banksLoaded=true;
    if (auto* fs=host->FileSystem()) {
        for (const char* path:{"/sounds/win/fmod/sc2.fev","/sounds/win/fmod/sc2_dlc1.fev"}) {
            auto resolved=fs->Resolve(path);
            if (host->LoadProject(resolved.c_str(),audio::ProjectSource::Game,1))
                log(gpg::STR_Printf("FMOD::LoadFEV: Loaded file [%s]",resolved.c_str()).c_str());
        }
    }
    for (const auto& v:pendingVolume) SetCategoryVolume(v.first,v.second);
    pendingVolume.clear();
    InitializeDucking();
    return false; // The original clears AL even after a successful load.
}

bool SoundManager::SetLOD(int value) {
    lod=value;
    LoadFEV();
    return LoadUserFEV();
}

} // namespace Moho
