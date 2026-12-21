#pragma once
#include "ScriptObject.h"
#include <array>
#include <string>
#include <vector>

namespace Moho {
class Sim;
class LuaMetatableFactory;
LuaMetatableFactory& AiPersonalityMethods();                                   // 0x1577cfc

struct SValuePair {
    float first=0,second=0;
};

// Positions match the AverageJoe row in AIPersonalityTemplate. Each
// numeric field is an ordered pair, including the fields read as a
// single value by the script interface.
class CAiPersonality : public CScriptObject {                                  // 0x1366338
public:
    CAiPersonality();                                                          // 0x672c50
    explicit CAiPersonality(Sim&);                                            // 0x672ed0
    ~CAiPersonality() override;                                                // 0x673230
    static void RegisterReflection();
    static int InstanceCount();                                               // 0x675c60
    gpg::RType* GetClass() const override;                                     // 0x6726e0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x672700
    void LoadTemplate();                                                       // 0x6734f0

    Sim* mSim=nullptr;                                                         // +0x34
    std::string mPersonalityName,mChatPersonality;              // +0x38,+0x54
    std::array<SValuePair,15> mPreferences{};                                 // +0x70
    std::vector<std::string> mFavouriteStructures;                            // +0xe8
    std::array<SValuePair,8> mUnitEmphasis{};                                  // +0xf8
    std::vector<std::string> mFavouriteUnits;                                 // +0x138
    std::array<SValuePair,6> mBehaviour{};                                     // +0x148
    float mWeight=0;                                                       // +0x178
};
} // namespace Moho
