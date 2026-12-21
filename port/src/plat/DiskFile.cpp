#include "../moho/DiskInternals.h"
#include "gpg/Str.h"
#include <windows.h>

namespace Moho::disk {
namespace {
struct Handle {
    HANDLE value;
    explicit Handle(HANDLE handle) : value(handle) {}
    ~Handle() { if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value); }
    Handle(const Handle&) = delete;
};

// 0x523a70. Keep the line ending returned by the OS.
void SetSystemError(DWORD code) {
    wchar_t* text = nullptr;
    if (FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_ALLOCATE_BUFFER,
                       nullptr, code, 0x400, reinterpret_cast<wchar_t*>(&text), 0, nullptr)) {
        Error() = gpg::STR_WideToUtf8(text);
        LocalFree(text);
    } else {
        Error() = gpg::STR_Printf("Unknown error 0x%08x", unsigned(code));
    }
}

HANDLE OpenRead(const char* path) {
    return CreateFileW(gpg::STR_Utf8ToWide(path).c_str(), GENERIC_READ, FILE_SHARE_READ,
                       nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
}

bool Size(HANDLE handle, DWORD& size) {
    if (handle == INVALID_HANDLE_VALUE) {
        SetSystemError(GetLastError());
        return false;
    }
    DWORD high = 0;
    size = GetFileSize(handle, &high);
    if (size == INVALID_FILE_SIZE || high) {
        SetSystemError(high ? ERROR_FILE_TOO_LARGE : GetLastError());
        return false;
    }
    return true;
}
} // namespace

gpg::MemBuffer<char> CopyLocal(const char* path) {                             // 0x471430
    Handle file(OpenRead(path));
    DWORD size, got;
    if (!Size(file.value, size)) return {};
    auto bytes = gpg::AllocMemBuffer(size);
    if (!ReadFile(file.value, bytes.mBegin, size, &got, nullptr) || got != size) {
        SetSystemError(GetLastError());
        return {};
    }
    return bytes;
}

gpg::MemBuffer<const char> MapLocal(const char* path) {                         // 0x474310
    Handle file(OpenRead(path));
    DWORD size;
    if (!Size(file.value, size)) return {};
    Handle mapping(CreateFileMappingW(file.value, nullptr, PAGE_READONLY, 0, 0, nullptr));
    if (!mapping.value) {
        // The original continues to MapViewOfFile on a null mapping.
        SetSystemError(ERROR_INVALID_HANDLE);
        return {};
    }
    auto begin = static_cast<const char*>(MapViewOfFile(mapping.value, FILE_MAP_READ, 0, 0, 0));
    if (!begin) {
        SetSystemError(GetLastError());
        return {};
    }
    std::shared_ptr<const char> owner(begin, [](const char* view) { UnmapViewOfFile(view); });
    return {owner, begin, begin + size};
}

bool StatLocal(const char* path, DiskFileInfo& out) {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!GetFileAttributesExW(gpg::STR_Utf8ToWide(path).c_str(),GetFileExInfoStandard,&data)) return false;
    out.flags = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ? 1u : 0u) |
                (data.dwFileAttributes & FILE_ATTRIBUTE_READONLY ? 2u : 0u);
    out.size = data.nFileSizeLow;
    out.fileTime = (uint64_t(data.ftLastWriteTime.dwHighDateTime)<<32) | data.ftLastWriteTime.dwLowDateTime;
    return true;
}

uint64_t ZipTime(uint16_t time, uint16_t date) {
    // 0x473a13 passes the ZIP time word as the date and the date as
    // the time. Keep that order and define the invalid-date result.
    FILETIME out{};
    if (!DosDateTimeToFileTime(time,date,&out)) return 0;
    return (uint64_t(out.dwHighDateTime)<<32) | out.dwLowDateTime;
}

} // namespace Moho::disk
