#pragma once
#include "SkirmishSetup.h"
#include <array>
#include <string>
#include <vector>

namespace Moho {
class Sim;
namespace ui {

// A copy of the completed match. No retained pointers to the simulation,
// its scripts, transient army stats or the frontend catalog.
struct PostGameReport {
    struct Player {
        unsigned army=0;
        int faction=0,team=-1;
        unsigned color=0;
        std::string name;
        bool won=false;
        int score=0;
        float fill=0;
        std::array<std::string,14> values;
        unsigned leaders=0;
        const char* FactionName() const;                                        // 0xca7c20
    };
    std::string mapName,mapshot;
    int ticks=0;
    std::vector<Player> players;
    unsigned localArmy=0;
    bool victory=false;

    static std::string FormatAmount(float value);

    // 0xca76e0 inserts each key into a string-ordered map. The PC detail
    // panels enumerate it per category, using the same key for translation.
    inline static constexpr const char* Keys[]={
        "Enemies_Commanders_Destroyed","Enemies_Experimentals_Destroyed",
        "Enemies_Killed","Units_History","Units_Killed",
        "Economy_Reclaimed_Mass","Economy_TotalConsumed_Energy","Economy_TotalConsumed_Mass",
        "Economy_TotalProduced_Energy","Economy_TotalProduced_Mass",
        "Economy_Research_Learned_Count","Economy_Research_Units_Unlocked",
        "Economy_TotalProduced_Research","Experience_Earned",
    };
};

// Call on the simulation thread before destroying the match. Teams are
// one-based lobby labels in army order. A missing or -1 label is blank.
PostGameReport CaptureSkirmishReport(const Sim&,const SkirmishSetup::Map&,
                                     const std::vector<int>& teams={},unsigned playerArmy=0);

} // namespace ui
} // namespace Moho
