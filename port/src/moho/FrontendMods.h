#pragma once
struct lua_State;
namespace Moho {
class CUserPrefs;
void LoadOfficialSessionMods(lua_State*);                                     // 0xc4c5e0
void ClearSessionMods(lua_State*);                                            // 0xc4c7e0

// This is a menu preference. Availability is supplied separately by the
// platform and module selection remains with GetOfficialDLCModForSession.
struct SessionModSettings {
    bool& enabled;                                                             // 0x18f60e3
    bool& skirmishChanged;                                                     // 0x18f70c4

    void MarkChanged() { skirmishChanged=true; }                               // 0xc49e70, 0xc582f0
    void SetEnabled(CUserPrefs&,lua_State*,bool);                              // 0xc4c1b0
};
} // namespace Moho
