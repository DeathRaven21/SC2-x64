#include "LocalGameDirectories.h"
#include "gpg/Str.h"
#include <algorithm>

namespace Moho {
std::string LocalGameDirectories::Game() const {
    std::wstring root;
    if (!localAppData || !localAppData(root)) return {};
    auto& names=GamePathNames::Get();
    return gpg::STR_WideToUtf8(root.c_str())+"\\"+names.publisher+"\\"+names.game+"\\";
}
std::string LocalGameDirectories::Cache() const {
    auto path=Game();
    std::replace(path.begin(),path.end(),'\\','/');
    path+="cache";
    if (createDirectory) createDirectory(path);
    return path;
}
void LocalGameDirectories::RequestCacheClear(const Operation& request) const {
    auto pattern=Cache()+"/*";
    std::replace(pattern.begin(),pattern.end(),'/','\\');
    pattern.push_back('\0');
    if (request) request(3,pattern.c_str(),0x414);
}
} // namespace Moho
