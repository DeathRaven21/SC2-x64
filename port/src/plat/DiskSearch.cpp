#include "../moho/VirtualFileSystem.h"
#include "gpg/Str.h"
#include <io.h>

namespace Moho {
std::vector<DiskSearchResult> DISK_Find(const char* pattern) {
    std::vector<DiskSearchResult> result;
    _wfinddata64i32_t entry{};
    intptr_t handle = _wfindfirst64i32(gpg::STR_Utf8ToWide(pattern).c_str(),&entry);
    if (handle==-1) return result;
    struct Guard {
        intptr_t handle;
        ~Guard() { _findclose(handle); }
    } guard{handle};
    do {
        result.push_back({gpg::STR_WideToUtf8(entry.name),(entry.attrib&_A_SUBDIR)!=0});
    } while (_wfindnext64i32(handle,&entry)!=-1);
    return result;
}
} // namespace Moho
