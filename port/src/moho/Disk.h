#pragma once
#include "gpg/MemBuffer.h"
#include "gpg/Stream.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Moho {

// The search path resolves a virtual name before any of the three disk
// entry points below. A resolved name can also designate a TOC member.
struct DiskFileInfo;
struct DiskMapping { std::string path, prefix; };
using DiskMappings = std::vector<DiskMapping>;
struct CVirtualFileSystem {
    virtual ~CVirtualFileSystem() = default;
    virtual void Reset(const DiskMappings&, const char* base) = 0;              // +0x04
    virtual void AddSearchPath(const char* path, const std::string& prefix,
                               bool directory, const char* alias = "") = 0;    // +0x08
    virtual std::string Resolve(const char* name, DiskFileInfo* = nullptr) = 0; // +0x0c
    virtual std::string ToVirtual(const char* path) = 0;                         // +0x10
    virtual bool GetInfo(const char* name, DiskFileInfo* = nullptr) = 0;         // +0x14
    virtual std::vector<std::string> List(const char* root, const char* pattern,
                                          bool recurse) = 0;                   // +0x18
    virtual std::vector<std::string> ListDirectories(const char* root) = 0;    // +0x1c
};
void DISK_SetFileSystem(std::unique_ptr<CVirtualFileSystem>);                   // 0x470e80
CVirtualFileSystem* DISK_GetFileSystem();                                      // 0x4754e0, borrowed

struct DiskFileInfo {
    uint32_t flags, size;
    uint64_t fileTime;
};
bool DISK_GetInfo(const char* path, DiskFileInfo* info = nullptr,
                  bool archivesOnly = false, bool tryPlatform = false);        // 0x4750b0
void DISK_Invalidate(const char* path);                                         // 0x4750f0
bool DISK_LoadCatalog(const char* directory, bool setRoot = true);              // 0x471dd0
bool DISK_HasCatalog();                                                        // 0x474f90
std::string DISK_ResolveCatalog(const char* path);                              // 0x474fc0
std::string DISK_CatalogName(const char* resolved);                             // 0x474ff0
bool DISK_CatalogInfo(const char* path, DiskFileInfo* info = nullptr);          // 0x475060
void DISK_ListCatalog(const char* directory, const char* pattern, bool recurse,
                      std::vector<std::string>& out);                          // 0x475020

class DiskMount;
using DiskMountPtr = std::shared_ptr<DiskMount>;
// Retain the returned reference while using paths under the archive. The
// last release removes its names and catalog bindings from the disk index.
DiskMountPtr DISK_Mount(const char* path, const char* alias = nullptr);         // 0x474f50
std::unique_ptr<gpg::Stream> DISK_OpenWrite(const char* path);                  // 0x475120
std::unique_ptr<gpg::Stream> DISK_Open(const char* path);                       // 0x475190
gpg::MemBuffer<char> DISK_CopyFile(const char* path);                           // 0x475220
gpg::MemBuffer<const char> DISK_ReadFile(const char* path);                     // 0x475430
std::string DISK_Normalize(const char* path);                                  // 0x4713d0
std::string DISK_LastError();                                                  // 0x475470
void DISK_SetError(int code);                                                  // 0x471350
void DISK_RegisterPreload(const char* name);                                   // 0x472720
void DISK_Preload(const char* name);                                           // 0x475260
void DISK_Evict(const char* name);                                             // 0x475380
void DISK_ClearPreloads();

} // namespace Moho
