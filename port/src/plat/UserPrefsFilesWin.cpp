#include "../moho/UserPrefsStore.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <filesystem>
#include <fstream>

namespace Moho {
bool WindowsUserPrefsFiles::LocalDirectory(std::wstring& root) const {
    if (local.empty()) return false;
    root=local;
    return true;
}
void WindowsUserPrefsFiles::Create(const std::wstring& directory) {
    CreateDirectoryW(directory.c_str(),nullptr);
}
bool WindowsUserPrefsFiles::Exists(const std::wstring& path) const {
    return GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES;
}
bool WindowsUserPrefsFiles::Publish(const std::wstring& from,const std::wstring& to,bool replace) {
    if (replace)
        return ReplaceFileW(to.c_str(),from.c_str(),nullptr,0,nullptr,nullptr)!=FALSE;
    return MoveFileW(from.c_str(),to.c_str())!=FALSE;
}
bool WindowsUserPrefsFiles::Write(const std::wstring& path,const CUserPrefs& data) {
    std::ofstream stream{std::filesystem::path(path)};
    if (!stream.is_open()) return false;
    data.WriteText(stream);
    stream.close();
    return !stream.fail();
}
} // namespace Moho
