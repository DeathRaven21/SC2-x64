#pragma once
#include "SpecialFileIndex.h"
#include <functional>
#include <optional>

struct lua_State;

namespace Moho {
struct SpecialFileServices;
namespace ui { struct ListBox; }

// A missing account and the profile-only fallback both use the selected
// local profile. The menu keeps each list's original device ordering.
struct ReplayFiles {
    using Account=std::function<std::optional<std::string>()>;
    std::function<void(SpecialFileIndex&)> enumerate;
    std::function<std::string()> directory,extension,profile;
    Account account;

    ReplayFiles()=default;
    ReplayFiles(lua_State*,SpecialFileServices&,Account={});
    void Refresh(ui::ListBox&) const;                                         // 0xc8af60
    std::string Path(const std::string& name,bool profileOnly=false) const;    // 0xc8b5f0
};
} // namespace Moho
