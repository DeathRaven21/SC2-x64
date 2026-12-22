#include "UserDirectories.h"
#include "LocalGameDirectories.h"
#include "Localization.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
const std::string publisherName="SquareEnix";                                 // 0x108e760
const std::string screenshots="screenshots";                                  // 0x108e8d0
} // namespace

void UserDirectories::CreateLegacyTree(lua_State* state) const {
    std::wstring path;
    if (!Documents(path)) return;
    auto& names=GamePathNames::Get();
    auto append=[&](const std::string& component) {
        path+=L"\\";
        path+=gpg::STR_Utf8ToWide(component.c_str());
        Create(path);
    };
    append(LOC(state,"<LOC Engine0020>My Games"));
    append(names.publisher);
    append(names.game);
}

std::string UserDirectories::Game(lua_State* state,const std::string& publisher) const {
    std::wstring root;
    if (!Documents(root)) return {};
    auto path=gpg::STR_WideToUtf8(root.c_str());
    path+="\\";
    path+=LOC(state,"<LOC Engine0020>My Games");
    path+="\\";
    path+=publisher;
    path+="\\";
    path+=GamePathNames::Get().game;
    path+="\\";
    return path;
}

std::string UserDirectories::Current(lua_State* state) const { return Game(state,publisherName); }
std::string UserDirectories::Legacy(lua_State* state) const { return Game(state,GamePathNames::Get().publisher); }

std::string UserDirectories::Screenshots(lua_State* state) const {
    auto path=Current(state)+screenshots+"\\";
    Create(gpg::STR_Utf8ToWide(path.c_str()));
    return path;
}
} // namespace Moho
