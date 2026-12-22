#include "UserDirectories.h"
#include "Localization.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
const std::string legacy="Gas Powered Games";                                 // 0x108e740
const std::string publisherName="SquareEnix";                                 // 0x108e760
const std::string gameName="Supreme Commander 2";                             // 0x108e780
const std::string screenshots="screenshots";                                  // 0x108e8d0
} // namespace

std::string UserDirectories::Game(lua_State* state,const std::string& publisher) const {
    std::wstring root;
    if (!Documents(root)) return {};
    auto path=gpg::STR_WideToUtf8(root.c_str());
    path+="\\";
    path+=LOC(state,"<LOC Engine0020>My Games");
    path+="\\";
    path+=publisher;
    path+="\\";
    path+=gameName;
    path+="\\";
    return path;
}

std::string UserDirectories::Current(lua_State* state) const { return Game(state,publisherName); }
std::string UserDirectories::Legacy(lua_State* state) const { return Game(state,legacy); }

std::string UserDirectories::Screenshots(lua_State* state) const {
    auto path=Current(state)+screenshots+"\\";
    Create(gpg::STR_Utf8ToWide(path.c_str()));
    return path;
}
} // namespace Moho
