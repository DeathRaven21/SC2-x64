#pragma once
#include "SaveSlot.h"
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <map>
#include <vector>

namespace Moho {
// The local player works in its private directory. The writer reserves
// <name>.sav.writing. Original PC filenames are accepted for loading only.
class LocalSaveSlots {
public:
    // Only an exact local skirmish row from this scan can be confirmed.
    // The opaque target binds the operation to the original file identity.
    struct Target;
    using Selection=std::shared_ptr<const Target>;
    using Writer=std::function<bool(const std::string&,std::string&)>;
    using RecycleBin=std::function<bool(const std::wstring&)>;
private:
    std::set<std::string> occupied;
    std::map<std::string,std::string> rows;
    std::map<std::string,Selection> local;
public:
    enum class Kind { Invalid, Skirmish, Campaign };
    // The preamble is sufficient to choose the menu. A destructive action
    // requires stronger validation than displaying a row.
    static Kind Inspect(const std::string& filename);
    // A preview slot uses .sav in both modes. The original launch carries
    // the official mod selection even when the map comes from the base game.
    static bool MatchesMods(const std::string& scenarioMods,bool dlc);
    enum class List { Write, Load, LoadDLC, WriteDLC };
    bool Scan(std::vector<std::string>& stems,Kind mode=Kind::Skirmish,List list=List::Load);
    // Select the exact leaf recorded for this row. Never silently fall back
    // to another file if the selected entry disappears.
    std::string Selected(const std::string& label,Kind mode) const;
    static std::string Resolve(const std::string& name,Kind mode,bool dlc=false);
    bool Used(const std::string& stem) const;
    // Recheck both names immediately before invoking the no-replace writer.
    bool Available(const std::string& filename);
    std::string Suggest() const;
    Selection Editable(const std::string& label) const;
    bool Replace(const Selection&,const Writer&,std::string& error) const;
    bool Recycle(const Selection&,const RecycleBin& sink={}) const;
};
// Replay actions use the exact selected filename, including its extension.
// An invalid or read-only import can be listed without becoming editable.
class LocalReplaySlots {
    std::map<std::string,LocalSaveSlots::Selection> files;
    bool Owns(const LocalSaveSlots::Selection&) const;
public:
    using Selection=LocalSaveSlots::Selection;
    static bool Matches(const std::string& filename,bool dlc);
    bool Scan(std::vector<std::string>& names,std::optional<bool> dlc={});
    Selection Editable(const std::string& filename) const;
    bool Replace(const Selection&,const LocalSaveSlots::Writer&,std::string& error) const;
    bool Recycle(const Selection&,const LocalSaveSlots::RecycleBin& sink={}) const;
};
} // namespace Moho
