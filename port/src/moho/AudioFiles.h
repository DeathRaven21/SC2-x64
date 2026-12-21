#pragma once
#include "Disk.h"
#include <functional>

namespace Moho::audio {

enum FileResult : int { Ok=0, CouldNotSeek=20, EndOfFile=22, NotFound=23 };

// The callbacks hand the stream itself to the mixer as its opaque handle.
// File lengths and transfer sizes in this interface are 32-bit.
struct Files {
    std::function<bool(const char*,DiskFileInfo*,bool,bool)> info=DISK_GetInfo;
    std::function<std::unique_ptr<gpg::Stream>(const char*)> open=DISK_Open;

    FileResult Open(const char* path,uint32_t& size,gpg::Stream*& handle,void*& data) const; // 0x50f600
    static FileResult Close(gpg::Stream*);                                     // 0x50f6a0
    static FileResult Read(gpg::Stream*,void*,uint32_t bytes,uint32_t& read); // 0x50f6c0
    static FileResult Seek(gpg::Stream*,uint32_t position);                   // 0x50f730
};

struct MemoryUsage {
    int32_t reserved,committed,total,smallFree,inUse;                             // 0xbbca20
};

struct Memory {
    static void* Allocate(uint32_t size);                                      // 0x50f5c0
    static void* Resize(void* ptr,uint32_t size);                              // 0x50f5d0
    static void Release(void* ptr);                                            // 0x50f5f0
    static void Report(const char* label,const MemoryUsage&,
                       const std::function<void(const char*)>& log);            // 0x50f770
};

} // namespace Moho::audio
