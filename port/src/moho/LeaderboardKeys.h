#pragma once

// Table lookup uses key identity. The same objects are used for initial
// requests and later score writes, even when display names have prefixes.
namespace Moho::board {
inline constexpr char WaitTime[]="WaitTime";
inline constexpr char Elo[]="EloRating_s2";
inline constexpr char RankedWins[]="Wins_s2";
inline constexpr char RankedLosses[]="Losses_s2";
inline constexpr char RankedGames[]="Games Played_s2";
inline constexpr char Wins[]="Wins";
inline constexpr char Losses[]="Losses";
inline constexpr char Games[]="Games Played";
inline constexpr char Betting[]="Betting Used";
inline constexpr char Players[]="Games Played Versus Players";
inline constexpr char AI[]="Games Played Versus AI";
inline constexpr char UEFvCybran[]="UEF 1v1 Wins Vs Cybran";
inline constexpr char UEFvIll[]="UEF 1v1 Wins Vs Illuminate";
inline constexpr char CybranvUEF[]="Cybran 1v1 Wins Vs UEF";
inline constexpr char CybranvIll[]="Cybran 1v1 Wins Vs Illuminate";
inline constexpr char IllvUEF[]="Illuminate 1v1 Wins Vs UEF";
inline constexpr char IllvCybran[]="Illuminate 1v1 Wins Vs Cybran";
inline constexpr char UEFPlays[]="UEF Plays";
inline constexpr char CybranPlays[]="Cybran Plays";
inline constexpr char IllPlays[]="Illuminate Plays";
inline constexpr char Bread[]="BreadButtered";
inline constexpr char Patch[]="Patch_1.25";
inline constexpr char DLC[]="ExtraButter1";
inline constexpr char Locale[]="Locale_";
inline constexpr char Ratio10[]="WinRatio10";
inline constexpr char Ratio25[]="WinRatio25";
inline constexpr char Ratio100[]="WinRatio100";
inline constexpr char Ratio500[]="WinRatio500";
inline constexpr char Ratio1000[]="WinRatio1000";
inline constexpr char TotalTime[]="TotalSkirmishTime";
inline constexpr char TotalScore[]="TotalSkirmishScore";
inline constexpr char ScoreOverTime[]="TotalSkirmishScoreOverTotalSkirmishTime";
inline constexpr char Kills[]="Units Killed";
inline constexpr char Built[]="Units Built";
inline constexpr char Mass[]="Mass Extracted";
inline constexpr char Energy[]="Energy Generated";
inline constexpr char Research[]="Research Points Generated";
inline constexpr char AvgKills[]="Average Units Killed/Game";
inline constexpr char AvgBuilt[]="Average Units Built/Game";
inline constexpr char AvgMass[]="Average Mass Extracted/Game";
inline constexpr char AvgEnergy[]="Average Energy Generated/Game";
inline constexpr char AvgResearch[]="Average Research Points Generated/Game";

inline constexpr const char* RankedKeys[]{WaitTime,Elo,RankedWins,RankedLosses,RankedGames};
inline constexpr const char* WinKeys[]{Wins,Losses,Ratio10,Ratio25,Ratio100,Ratio500,Ratio1000};
inline constexpr const char* ScoreKeys[]{TotalTime,TotalScore,ScoreOverTime};
inline constexpr const char* CounterKeys[]{
    Kills,Built,Mass,Energy,Research,AvgKills,AvgBuilt,AvgMass,AvgEnergy,AvgResearch,Games
};
inline constexpr const char* SharedKeys[]{
    Betting,Players,AI,UEFvCybran,UEFvIll,CybranvUEF,CybranvIll,IllvUEF,IllvCybran,
    UEFPlays,CybranPlays,IllPlays
};
inline constexpr const char* ProfileKeys[]{Wins,Losses,Bread,Patch,DLC};
} // namespace Moho::board
