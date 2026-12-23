#pragma once
#include "SaveSlot.h"
#include <set>
#include <vector>

namespace Moho {
// The local player works in its private directory. Only plain .sav names
// can enter the simulation, and the writer reserves <name>.sav.writing.
class LocalSaveSlots {
    std::set<std::string> occupied;
public:
    enum class Kind { Invalid, Skirmish, Campaign };
    // The preamble is sufficient to choose the menu. Read the actual
    // scenario and manager only when the selected archive is loaded.
    static Kind Inspect(const std::string& filename);
    bool Scan(std::vector<std::string>& stems,Kind mode=Kind::Skirmish);
    bool Used(const std::string& stem) const;
    // Recheck both names immediately before invoking the no-replace writer.
    bool Available(const std::string& filename);
    std::string Suggest() const;
    static bool Readable(const std::string& filename);
};
} // namespace Moho
