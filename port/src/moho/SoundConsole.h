#pragma once
#include "ConsoleVariables.h"
#include "SoundManager.h"
#include "gpg/Decimal.h"

namespace Moho {

class SoundCommands {
    SoundManager* manager;
    audio::Settings& config;
    TConVar<bool> events,overrides,limit,disable,verbose;
    TConVar<float> fade;
    TConVar<bool> delay;
    CConFunc threshold,attack,release,gain,report,freeData,freeVoice;
    SoundManager& Get() { return manager ? *manager : SoundManager::Get(); }

    CConFunc Parameter(Console& c,const char* name,unsigned index) {          // 0x513cd0..0x513e50
        return CConFunc(c,name,"",[this,index](const ConsoleArgs& args) {
            if (args.size()==2)
                Get().SetCompressor(index,float(gpg::STR_Atof(args[1].c_str())));
        });
    }
public:
    explicit SoundCommands(Console& c,SoundManager* local=nullptr)
        : manager(local),config(local ? local->settings : audio::Settings::Get()),
          events(c,"snd_LogEvents","Log each FMOD event request as it occurs",config.logEvents),
          overrides(c,"snd_LogOverride","Log each VO event that cancels a previously playing one",
                    config.logOverride),
          limit(c,"snd_EnforceVOLimit","",config.enforceVOLimit),
          disable(c,"snd_Disable","Disable audio",config.disabled),
          verbose(c,"snd_VerboseLog","Verbose logging information for audio",config.verbose),
          fade(c,"snd_DuckFadeTime","Duck fade time",config.duckFadeTime),
          delay(c,"snd_EnableEventDelay","Load events asynchronously and play when ready",
                config.eventDelay),
          threshold(Parameter(c,"snd_SetCompressorThreshold",0)),
          attack(Parameter(c,"snd_SetCompressorAttack",1)),
          release(Parameter(c,"snd_SetCompressorRelease",2)),
          gain(Parameter(c,"snd_SetCompressorGain",3)),
          // The original performance report callback only gets the singleton.
          report(c,"snd_PerfReport","",[this](const ConsoleArgs&) { (void)Get(); }),
          freeData(c,"snd_FreeEventData","",[this](const ConsoleArgs&) { Get().UnloadEventData(); }),
          freeVoice(c,"snd_FreeVOData","",[this](const ConsoleArgs&) { Get().UnloadVoice(); }) {}
};

} // namespace Moho
