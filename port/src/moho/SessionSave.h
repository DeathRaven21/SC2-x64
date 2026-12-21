#pragma once
#include "SelectionConsole.h"
#include <memory>
#include <string>

namespace gpg { struct RRef; class ReadArchive; class WriteArchive; }

namespace Moho {
struct SSessionSaveData {
    SavedSelectionSets mSelectionSets;                                          // +0
    bool mVersion2=false;                                                       // +0xc, derived from the type version
};

void SESSION_RegisterSaveData();
gpg::ReadArchive& ReadSessionSaveData(gpg::ReadArchive&,std::shared_ptr<SSessionSaveData>&,
                                      gpg::RRef* owner=nullptr);                // 0xa7dc60
gpg::WriteArchive& WriteSessionSaveData(gpg::WriteArchive&,const std::shared_ptr<SSessionSaveData>&,
                                        gpg::RRef* owner=nullptr);              // 0xa7ddd0
} // namespace Moho
