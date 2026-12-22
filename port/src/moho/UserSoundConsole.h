#pragma once
#include "ConsoleVariables.h"
#include "SoundManager.h"
#include "UserSound.h"

namespace Moho {
class UserSoundConsole {
public:
    explicit UserSoundConsole(Console& c)
        : relative(c,"snd_HeadRelative2D","Set positions on sounds not flagged as positional (for head relative settings)",headRelative),
          depth(c,"snd_HeadRelativeDepth","Set head relative depth for snd_HeadRelative2D",headRelativeDepth),
          discarded(c,"snd_LogDiscardedEvents","Log discarded sound events",CUserSoundManagerImpl::logDiscarded),
          screen(c,"snd_UseScreenPos","",CUserSoundManagerImpl::useScreenPos),
          budget(c,"snd_AllowedUpdateTime","",allowedUpdateTime),
          listener(c,"snd_ListenerYPosMult","Multiplier for the Y Position passed to FMOD for the listener position",
                   CUserSoundManagerImpl::listenerYPosMult),
          reverb(c,"snd_SetReverb","Activate an ambient reverb by name",SetReverb) {}

    static inline bool headRelative=false;                                     // 0x18ca64c
    static inline float headRelativeDepth=1,allowedUpdateTime=.05f;           // 0x1526568, 0x152656c
private:
    static void SetReverb(const ConsoleArgs& args) {                           // 0xa9f9e0
        if (args.size()<2) ConsolePrint("usage: setreverb <preset>");
        else SoundManager::Get().SetAmbientReverb(args[1]);
    }
    TConVar<bool> relative;
    TConVar<float> depth;
    TConVar<bool> discarded,screen;
    TConVar<float> budget,listener;
    CConFunc reverb;
};
} // namespace Moho
