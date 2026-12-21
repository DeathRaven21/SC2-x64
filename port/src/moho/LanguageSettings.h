#pragma once
#include "LuaBindings.h"
#include <string>

namespace Moho {

// Shared movie and text settings are initialized once by the UI manager.
// The simulation and user VMs can both update them.
class LanguageSettings {
public:
    static LanguageSettings& Get();
    int subtitleChannel=0;
    int audioTrack=0;
    bool whitespaceWrap=true;
    void SetSubtitleChannel(int channel) { subtitleChannel=channel; }          // 0xb258d0
    void SetAudioTrack(int track) { audioTrack=track; }                        // 0xb258e0
    void SetWhitespaceWrap(bool enabled) { whitespaceWrap=enabled; }           // 0xb258f0
    void SetLanguageId(std::string language);                                // 0xb25900
    std::string GetLanguageId() const { return mLanguage; }                    // 0xb25960
private:
    std::string mLanguage="US";
};

extern const LuaBinding UILanguageBindings[4];
extern const LuaBinding SimLanguageBindings[3];
void RegisterUILanguage(lua_State*);
void RegisterSimLanguage(lua_State*);
void RegisterUserPlatform(lua_State*);

} // namespace Moho
