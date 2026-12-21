#include "../moho/DiskBootstrap.h"
#include "gpg/Str.h"
#include <windows.h>
#include <shellapi.h>

namespace Moho {
std::string DISK_LaunchDirectory(const wchar_t* commandText) {
    int count = 0;
    auto args = CommandLineToArgvW(commandText ? commandText : GetCommandLineW(),&count);
    if (!args) return {};
    struct Release {
        wchar_t** value;
        ~Release() { LocalFree(value); }
    } owner{args};
    if (!count) return {};
    auto name = gpg::STR_WideToUtf8(args[0]);
    // _fullpath on the UTF-8 bytes uses the narrow Win32 API in this build.
    std::string full(MAX_PATH,'\0');
    auto countBytes = GetFullPathNameA(name.c_str(),DWORD(full.size()),full.data(),nullptr);
    if (countBytes>=full.size()) {
        full.resize(countBytes);
        countBytes = GetFullPathNameA(name.c_str(),DWORD(full.size()),full.data(),nullptr);
    }
    if (!countBytes || countBytes>=full.size()) return {};
    return disk::Path(full.c_str()).Parent().Generic();
}
} // namespace Moho
