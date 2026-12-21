#pragma once
#include "STIStringMap.h"
#include <string>

// Player metadata in the optional GameSessionManager record of a save.
// Unidentified fields use the offsets in the original 0xa4-byte record.
struct GSMPlayerData {
    long long mId=0;
    bool mUnknown08=false;
    float mUnknown0C=0;
    unsigned mUnknown10=~0u;
    int mUnknown14=-1,mUnknown18=0,mUnknown1C=0,mUnknown20=0,mUnknown24=1;
    unsigned char mUnknown28=0,mUnknown29=0;
    bool mUnknown2A=false,mUnknown2B=false,mUnknown2C=false,mUnknown2D=false,mUnknown2E=false;
    unsigned mUnknown30=0;
    bool mUnknown34=false;
    unsigned char mUnknown35=0;
    bool mUnknown36=false;
    float mUnknown38=0;
    bool mUnknown3C=false;
    std::string mUnknown40="Uninitialized",mUnknown5C="Uninitialized",mDifficulty="easy";
    Moho::STIStringMap mUnknown94;

    static void RegisterReflection();
};
