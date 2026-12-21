#include "../moho/DiskLua.h"
#include <windows.h>

namespace Moho::disk {
std::array<unsigned,7> LocalWriteTime(uint64_t fileTime) {
    FILETIME utc{DWORD(fileTime),DWORD(fileTime>>32)}, local{};
    SYSTEMTIME date{};
    if (!fileTime || !FileTimeToLocalFileTime(&utc,&local) || !FileTimeToSystemTime(&local,&date))
        return {};
    return {date.wYear,date.wMonth,date.wDay,date.wDayOfWeek,date.wHour,date.wMinute,date.wSecond};
}
} // namespace Moho::disk
