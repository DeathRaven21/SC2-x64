#pragma once
#include "GSMGameData.h"
#include "SavedGameHeader.h"
#include "SessionSave.h"
#include "gpg/Archive.h"
#include <array>
#include <cstdio>
#include <string>

namespace Moho {

// This block precedes the first binary archive token. The game updates the
// payload length and preview length after the writer finishes the simulation.
struct SavedGamePreamble {
    unsigned mSignature=0x484d4752;                                             // "RGMH"
    unsigned mVersion=1;
    unsigned mSize=0x2028;
    unsigned mPayloadLow=0,mPayloadHigh=0,mPreviewBytes=0;
    std::array<unsigned char,16> mProduct{
        0x3a,0xb4,0x42,0xfa,0x15,0x1f,0x70,0x4f,0xb0,0x8f,0x3e,0x7c,0x02,0x5b,0xbc,0x68};
    std::array<wchar_t,0x1000> mText{};
};
static_assert(sizeof(SavedGamePreamble)==0x2028);

struct SavedGameManager {
    GSMGameData mGame;
    unsigned mIndex=0;
    bool mPresent=false;
};

void SESSION_RegisterSavedGame();
bool ReadSavedGamePreamble(FILE*,SavedGamePreamble&);
bool IsSavedGame(const std::string& path);                                     // 0xa77030

struct SFileStarCloser {                                                       // 0xa7df50
    void operator()(FILE* file) const noexcept {
        if (file) std::fclose(file);
    }
};

struct SavedGameReader {
    explicit SavedGameReader(std::string path);                                // 0xa775a0
    bool Open();                                                               // 0xa777e0
    std::shared_ptr<SSessionSaveData> ReadSession();                            // 0xa77ce0
    SavedGameManager ReadManager();                                             // 0xa779c0
    std::string mPath;
    std::unique_ptr<gpg::ReadArchive> mArchive;
    SSavedGameHeader mHeader;
};
} // namespace Moho
