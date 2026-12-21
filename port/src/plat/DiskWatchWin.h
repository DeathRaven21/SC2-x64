#pragma once
#include "../moho/DiskWatch.h"
#include <windows.h>

namespace Moho::disk {

// Keep OS calls at the platform boundary. A test can supply a complete
// synthetic overlapped-I/O source without opening any handles.
struct WatchApi {
    decltype(&::CreateFileA) directory=::CreateFileA;
    decltype(&::CreateFileW) file=::CreateFileW;
    decltype(&::ReadDirectoryChangesW) start=::ReadDirectoryChangesW;
    decltype(&::GetOverlappedResult) result=::GetOverlappedResult;
    decltype(&::GetLastError) error=::GetLastError;
    decltype(&::CancelIoEx) cancel=::CancelIoEx;
    decltype(&::CloseHandle) close=::CloseHandle;
};
std::unique_ptr<DiskWatchSource> OpenDirectory(const char*,const WatchApi&);
bool FileAvailable(const char*,const WatchApi&);

} // namespace Moho::disk
