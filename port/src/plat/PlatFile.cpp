// Win32 implementations of include/gpg/Platform.h (files).
#include "gpg/Platform.h"
#include <windows.h>

void* PLAT_CreateFileW(const wchar_t* name, uint32_t access, uint32_t share, uint32_t creation, uint32_t flags) {
    return CreateFileW(name, access, share, nullptr, creation, flags, nullptr);
}
bool PLAT_SetFilePointerEx(void* handle, int64_t distance, int64_t* newPosition, uint32_t method) {
    LARGE_INTEGER d, n; d.QuadPart = distance; n.QuadPart = 0;
    if (!SetFilePointerEx(handle, d, newPosition ? &n : nullptr, method)) return false;
    if (newPosition) *newPosition = n.QuadPart;
    return true;
}
bool PLAT_ReadFile(void* handle, void* buffer, uint32_t size, uint32_t* got) {
    DWORD n = 0; BOOL ok = ReadFile(handle, buffer, size, &n, nullptr); *got = n; return ok != 0;
}
bool PLAT_WriteFile(void* handle, const void* buffer, uint32_t size, uint32_t* written) {
    DWORD n = 0; BOOL ok = WriteFile(handle, buffer, size, &n, nullptr); *written = n; return ok != 0;
}
void PLAT_CloseHandle(void* handle) { CloseHandle(handle); }
