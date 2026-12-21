#pragma once
#include "GSMPlayerData.h"
#include <map>
#include <set>
#include <string>

// Optional GameSessionManager settings between the UI and simulation
// sections of a game save. Unknown names retain their verified x86 offsets.
struct GSMGameData {
    long long mId=0;
    long long mUnknown08=0;
    bool mUnknown10=false;                           // Not serialized
    unsigned mUnknown14=0;
    std::multimap<unsigned char,GSMPlayerData> mPlayers;
    unsigned char mUnknown24=0;
    unsigned char mUnknown25=0;
    unsigned mUnknown28=0;
    unsigned mUnknown2C=0;                           // Not serialized
    unsigned mUnknown30=3;                           // Not serialized
    unsigned long long mUnknown38=0;
    unsigned mUnknown40=0;
    unsigned short mUnknown44=0;
    std::string mUnknown48;
    std::string mUnknown64;
    unsigned char mUnknown80=0;
    std::string mUnknown84;
    std::string mVictory="demoralization";
    unsigned mUnknownBC=0;
    unsigned mUnknownC0=1;
    std::set<std::string> mOptions;
    bool mUnknownD0=false;
    bool mUnknownD1=false;                           // Not serialized
    int mUnknownD4=0;
    int mUnknownD8=1;
    bool mUnknownDC=false;
    bool mUnknownDD=false;
    std::string mSpawn="fixed";
    int mUnitCap=500;
    std::string mUnknown100="On";
    std::string mUnknown11C="Off";
    std::string mUnknown138="Off";
    bool mUnknown154=true;
    int mUnknown158=2;
    bool mUnknown15C=false;
    std::string mUnknown160;
    bool mUnknown17C=false;
    std::string mUnknown180;
    bool mUnknown19C=false;
    unsigned mUnknown1A0=0;                          // Not serialized
    bool mUnknown1A4=false;
    bool mUnknown1A5=false;
    float mUnknown1A8=0;
    float mUnknown1AC=0;
    float mUnknown1B0=0;                             // Not serialized
    bool mUnknown1B4=false;
    bool mUnknown1B5=false;
    bool mUnknown1B6=false;
    bool mUnknown1B7=false;                          // Not serialized

    static void RegisterReflection();
};
