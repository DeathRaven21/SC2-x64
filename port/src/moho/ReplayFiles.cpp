#include "ReplayFiles.h"
#include "Path.h"
#include "SpecialFileLua.h"
#include "UIListBox.h"
#include "UserOptions.h"
#include <cstring>

namespace Moho {
ReplayFiles::ReplayFiles(lua_State* L,SpecialFileServices& host,Account current)
    : account(std::move(current)) {
    directory=[L,&host]{return host.paths.Replays(L);};
    extension=[&host]{return host.paths.ReplayExtension();};
    profile=[L]{return GetUserProfileName(L);};
    enumerate=[L,&host](SpecialFileIndex& files) {
        auto root=host.paths.Replays(L);
        auto suffix=host.paths.ReplayExtension();
        FindSpecialFiles(host,root,suffix,files);
    };
}

void ReplayFiles::Refresh(ui::ListBox& list) const {
    SpecialFileIndex files;
    if (enumerate) enumerate(files);
    list.Clear();
    auto id=account?account():std::nullopt;
    if (id) {
        auto entry=files.find(*id);
        if (entry!=files.end()) {
            const auto& names=entry->second;
            for (auto it=names.rbegin();it!=names.rend();++it) {
                const char* suffix=PATH_Extension(it->c_str());
                auto name=PATH_FileName(it->c_str(),true);
                if (suffix && extension && !_stricmp(suffix,extension().c_str())) list.Append(name.c_str());
            }
        }
    }
    // Only compare against the account prefix. Repeated local names stay
    // in the result, even when their spelling differs only in case.
    auto count=list.items.size();
    auto entry=files.find(profile?profile():std::string{});
    if (entry==files.end()) return;
    for (auto& file:entry->second) {
        auto name=PATH_FileName(file.c_str(),true);
        std::size_t i=0;
        while (i<count && _stricmp(list.items[i].c_str(),name.c_str())) ++i;
        if (i==count) list.Append(name.c_str());
    }
}

std::string ReplayFiles::Path(const std::string& name,bool profileOnly) const {
    auto dir=directory?directory():std::string{};
    auto suffix=extension?extension():std::string{};
    auto id=!profileOnly && account?account():std::nullopt;
    auto owner=id?*id:profile?profile():std::string{};
    return dir+owner+"\\"+name+"."+suffix;
}
} // namespace Moho
