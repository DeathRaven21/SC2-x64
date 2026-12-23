#pragma once
#include "SaveLoadFiles.h"
#include "SaveLoadMenu.h"

namespace Moho {
// Bind to SaveLoadMenuHost::refreshList. The desktop has a scrollable list,
// while the controller displays a window of nine selection buttons.
struct SaveLoadRows {
    SaveLoadFiles& files;
    std::function<std::string()> suggest;
    std::function<unsigned(const char*)> color;
    void operator()(SaveLoadMenu&) const;                                      // 0xc8e200
};
} // namespace Moho
