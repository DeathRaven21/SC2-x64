#pragma once
#include "AudioEvent.h"
#include <atomic>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace Moho {

class SharedRandom;
class CommandLine;

class SoundManager {
public:
    explicit SoundManager(audio::Settings& settings=audio::Settings::Get());   // 0x50f970
    static SoundManager& Get();                                               // 0x50fd20

    bool Initialize(audio::Host&,const CommandLine&);                         // 0x50fd80
    // An already opened native mixer needs no device or middleware setup.
    bool AttachMixer(audio::Mixer&);
    void Shutdown();                                                         // 0x510570
    void SetCompressor(unsigned index,float value);                           // 0x510460
    void UnloadEventData();                                                  // 0x5105b0
    void UnloadVoice();                                                      // 0x510890
    bool SetLOD(int);                                                        // 0x510e30

    bool FindBaseVolume(const std::string&,float& result) const;              // 0x511370
    void SetCategoryVolume(const std::string&,float scale);                   // 0x5113b0
    float CategoryVolume(const std::string&);                                 // 0x511520
    void SetCategoryMute(const std::string&,bool);                             // 0x5122b0
    void MuteMaster(bool value);                                             // 0x512090
    void MuteEffects(bool value);                                            // 0x512140
    void MuteExcept(const std::string&);                                      // 0x511600
    void UnmuteAll();                                                         // 0x5116c0
    void StopAllSounds();                                                     // 0x512430

    unsigned Duck(float decibels);                                           // 0x511720
    void EndDuck(unsigned id);                                                // 0x5117d0
    void AdvanceDuck(float elapsed);                                         // 0x51120f
    void Mix(const float* input,float* output,unsigned frames,int channels) const; // 0x511e80
    void SetAmbientReverb(const std::string&);                                // 0x5118a0
    void EnableReverb(bool enabled);                                          // 0x511910
    void ActivateMusicCue(const std::string&);                                // 0x511a60
    void SetMusicParameter(const std::string&,float);                          // 0x511b50
    void SetAudioParameter(const std::string&,float);                          // 0x512320

    bool AdmitVoice(audio::Event*);                                          // 0x510f30
    bool CheckChance(audio::Event*) const;                                   // 0x511010
    bool CheckLOD(audio::Event*) const;                                      // 0x511080
    bool GetEvent(const char* path,SoundHandle&);                            // 0x511c40
    // 0x5110f0, 0x512040. A null vector leaves that component unchanged.
    void SetListener(const gpg::Vector3* position,const gpg::Vector3* velocity,
                     const gpg::Vector3* forward,const gpg::Vector3* up) {
        if (system) system->SetListener(0,position,velocity,forward,up);
    }
    void Update(float elapsed);                                              // 0x511150
    void AppendLabels(std::vector<SoundLabel>&) const;                       // 0x5124b0

    audio::Settings& settings;
    audio::Mixer* system=nullptr;
    std::atomic<float> gain{1};
    std::map<unsigned,float> ducks;
    std::map<std::string,float> parameters,baseVolume;
    std::vector<std::pair<std::string,float>> pendingVolume;
    std::vector<audio::Event*> events,waiting;
    std::string localizedFEV="SC2_VO.fev";
    float compressor[4]={-3.f,75.f,20.f,0.f};
    bool reverbEnabled=true;
    audio::Reverb reverb{};
    bool profileMemory=false,safeMode=false;
    int musicCue=-1,lod=1;
    float fadeElapsed=0,fadeDuration=0,fadeFrom=1,fadeTo=1;
    std::atomic<audio::Event*> voice{nullptr};
    audio::Prompt* prompt=nullptr;
    bool banksLoaded=false;
    bool noReverb=false,profileAudio=false;
    SharedRandom* random=nullptr;
    std::function<int()> chanceRandom;
    static double Timestamp();                                               // 0x518230
    std::function<void(const char*)> log;
private:
    audio::Host* host=nullptr;
    audio::Processor* duckUnit=nullptr;
    audio::Processor* compressorUnit=nullptr;
    bool Configure(const CommandLine&);
    void InitializeDucking();                                                // 0x510360
    void InitializeCompressor();                                             // 0x5104b0
    void PreloadBanks();                                                     // 0x510670
    void PreloadEventData();                                                 // 0x510790
    bool LoadUserFEV();                                                      // 0x5108e0
    bool LoadFEV();                                                          // 0x510bc0
    unsigned nextDuck=0;
    std::mutex duckMutex;
};

} // namespace Moho
