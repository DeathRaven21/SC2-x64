#include "SaveLoadFiles.h"
#include "DiskInternals.h"
#include "Path.h"
#include "UserOptions.h"
#include "gpg/Str.h"
#include <cstring>

namespace Moho {
void SaveLoadFiles::Enumerate(bool campaign,SpecialFileIndex& index,std::string& root,
                              std::string& extension) const {
    root=storage.paths.SaveGames(state);
    extension=storage.paths.SaveExtension(campaign);
    FindSpecialFiles(storage,root,extension,index);
}

std::string SaveLoadFiles::Profile() const {
    return GetUserProfileName(state);
}

bool SaveLoadFiles::Matches(const std::string& filename,bool campaign) const {
    auto* suffix=PATH_Extension(filename.c_str());
    return suffix && !_stricmp(suffix,storage.paths.SaveExtension(campaign).c_str());
}

bool SaveLoadFiles::Stat(const std::string& path,DiskFileInfo& result) const {
    auto stat=storage.stat?storage.stat:disk::StatLocal;
    return stat(path.c_str(),result);
}

std::string SaveLoadFiles::Path(const std::string& name,bool campaign,bool profileOnly) const {
    auto root=storage.paths.SaveGames(state);
    auto extension=storage.paths.SaveExtension(campaign);
    auto id=!profileOnly && account?account():std::nullopt;
    auto owner=id?*id:Profile();
    return root+owner+"\\"+name+"."+extension;
}

std::string SaveLoadFiles::Latest(bool campaign) const {
    SpecialFileIndex index;
    std::string root,extension;
    Enumerate(campaign,index,root,extension);
    auto profile=Profile();
    auto id=account?account():std::nullopt;
    std::string result;
    std::uint64_t latest=0;
    // The first maximum in profile-map order wins. Unlike the displayed
    // list this walks each matching vector from the beginning.
    for (auto& entry:index) {
        if (entry.first!=profile && (!id || entry.first!=*id)) continue;
        for (auto& file:entry.second) {
            if (!Matches(file,campaign)) continue;
            DiskFileInfo info{};
            if (Stat(root+entry.first+"\\"+file,info) && info.fileTime>latest) {
                latest=info.fileTime;
                result=PATH_FileName(file.c_str(),true);
            }
        }
    }
    return result;
}

std::string SaveLoadFiles::Date(const std::string& path) const {
    constexpr auto format="%d/%d/%d - %d:%02d:%02d";
    DiskFileInfo info{};
    if (Stat(path,info)) {
        auto local=storage.localTime?storage.localTime:disk::LocalWriteTime;
        auto date=local(info.fileTime);
        return gpg::STR_Printf(format,int(date[1]),int(date[2]),int(date[0]),
                               int(date[4]),int(date[5]),int(date[6]));
    }
    LocalDate date{};
    GameDateTime::Capture(clock).Local(date);
    return gpg::STR_Printf(format,date.month,date.day,date.year,date.hour,date.minute,date.second);
}
} // namespace Moho
