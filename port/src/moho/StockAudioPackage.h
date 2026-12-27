#pragma once
#include "VerifiedAudioFile.h"
#include <filesystem>
#include <string>

namespace Moho::audio {
// The Windows player stores its own x86 PC event companion as RCDATA.
// Publish a copy only when the installed PC audio path is actually used.
// Keep the directory and verified image open until CreateProcess returns.
class StockAudioPackage {
    const std::filesystem::path profile;
    const uint32_t bytes;
    const char* const digest;
    HANDLE directory=INVALID_HANDLE_VALUE;
    VerifiedAudioFile verified;
    std::filesystem::path ready;

    static bool Install(const std::filesystem::path& target,const void* image,DWORD size) {
        HANDLE file=CreateFileW(target.c_str(),GENERIC_WRITE|DELETE,0,nullptr,CREATE_NEW,
                                FILE_ATTRIBUTE_NORMAL,nullptr);
        if (file==INVALID_HANDLE_VALUE) return GetLastError()==ERROR_FILE_EXISTS;
        DWORD count=0;
        bool ok=WriteFile(file,image,size,&count,nullptr) && count==size && FlushFileBuffers(file);
        if (!ok) {
            // Only our new, incomplete file can be discarded.
            FILE_DISPOSITION_INFO remove{TRUE};
            SetFileInformationByHandle(file,FileDispositionInfo,&remove,sizeof(remove));
        }
        return CloseHandle(file) && ok;
    }

public:
    StockAudioPackage(const std::filesystem::path& profile,uint32_t bytes,const char* digest)
        :profile(profile),bytes(bytes),digest(digest) {}
    StockAudioPackage(const StockAudioPackage&)=delete;
    StockAudioPackage& operator=(const StockAudioPackage&)=delete;
    ~StockAudioPackage() { if (directory!=INVALID_HANDLE_VALUE) CloseHandle(directory); }

    const std::filesystem::path& Path() const { return ready; }
    bool Open(std::string& error) {
        if (!ready.empty()) return true;
        error="Cannot read the bundled PC audio helper. Reinstall this preview.";
        HMODULE player=GetModuleHandleW(nullptr);
        HRSRC resource=FindResourceW(player,MAKEINTRESOURCEW(311),MAKEINTRESOURCEW(10));
        if (!resource || !bytes || SizeofResource(player,resource)!=bytes) return false;
        HGLOBAL data=LoadResource(player,resource);
        const void* image=data?LockResource(data):nullptr;
        if (!image || std::strlen(digest)!=64) return false;

        error="Cannot open the Audio folder in the preview profile.";
        if (!profile.is_absolute()) return false;
        // Keep independent builds of the same preview separate.
        auto folder=profile/("Audio-"+std::string(digest,16));
        if (!CreateDirectoryW(folder.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS)
            return false;
        directory=CreateFileW(folder.c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,
                              nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        BY_HANDLE_FILE_INFORMATION info{};
        if (directory==INVALID_HANDLE_VALUE || !GetFileInformationByHandle(directory,&info) ||
            !(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) ||
            (info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)) return false;
        auto target=folder/L"SC2-StockAudio32.exe";
        error="Cannot install SC2-StockAudio32.exe in the preview profile.";
        if (!Install(target,image,bytes)) return false;
        error="The cached PC audio helper does not match this build. Check the preview's Audio folder.";
        if (!verified.check(target.c_str(),bytes,digest)) return false;
        ready=target;
        error.clear();
        return true;
    }
};
} // namespace Moho::audio
