#pragma once
#include "SaveSlot.h"
#include <set>
#include <map>
#include <vector>

namespace Moho {
// The local player works in its private directory. The writer reserves
// <name>.sav.writing. Original PC filenames are accepted for loading only.
class LocalSaveSlots {
    std::set<std::string> occupied;
    std::map<std::string,std::string> rows;
public:
    enum class Kind { Invalid, Skirmish, Campaign };
    // The preamble is sufficient to choose the menu. Read the actual
    // scenario and manager only when the selected archive is loaded.
    static Kind Inspect(const std::string& filename);
    enum class List { Write, Load, LoadDLC };
    bool Scan(std::vector<std::string>& stems,Kind mode=Kind::Skirmish,List list=List::Load);
    // Select the exact leaf recorded for this row. Never silently fall back
    // to another file if the selected entry disappears.
    std::string Selected(const std::string& label,Kind mode) const;
    static std::string Resolve(const std::string& name,Kind mode,bool dlc=false);
    bool Used(const std::string& stem) const;
    // Recheck both names immediately before invoking the no-replace writer.
    bool Available(const std::string& filename);
    std::string Suggest() const;
};
} // namespace Moho
