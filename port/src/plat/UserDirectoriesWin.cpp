#include "../moho/UserDirectories.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>

namespace Moho {
UserDirectories& UserDirectories::Get() {
    struct WindowsDirectories final : UserDirectories {
        bool Documents(std::wstring& result) const override {
            wchar_t path[MAX_PATH]{};
            if (FAILED(SHGetFolderPathW(nullptr,CSIDL_PERSONAL,nullptr,SHGFP_TYPE_CURRENT,path))) return false;
            result=path;
            return true;
        }
        void Create(const std::wstring& path) const override {
            if (!CreateDirectoryW(path.c_str(),nullptr)) (void)GetLastError();
        }
    };
    static WindowsDirectories instance;
    return instance;
}
} // namespace Moho
