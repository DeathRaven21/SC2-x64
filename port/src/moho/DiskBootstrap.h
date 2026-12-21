#pragma once
#include "VirtualFileSystem.h"
#include "LuaBindings.h"

namespace Moho {

struct DiskBootstrapServices {
    // The command line is borrowed by the VFS until its replacement.
    DiskSearchServices search{};
    // The launcher's read policy applies to the initial script. Extra I/O
    // in the private script state requires separate, explicit callbacks.
    gpg::MemBuffer<const char> (*read)(const char*) = DISK_ReadFile;
    gpg::MemBuffer<const char> (*include)(const char*) = nullptr;
    std::vector<DiskSearchResult> (*directory)(const char*) = nullptr;
    std::wstring (*folder)(unsigned id) = nullptr;
    const wchar_t* (*commandText)() = nullptr;
};

extern const LuaBinding DiskFolderBinding;
bool DISK_RunScript(lua_State*, const char* path,
                    const LuaReference* environment = nullptr);                // 0x502230
bool DISK_Initialize(std::string initFile, const char* launchDir,
                     DiskBootstrapServices = {});                              // 0x475500
bool DISK_Reload(const char* catalogDir, DiskBootstrapServices = {});           // 0x474870
std::string DISK_LaunchDirectory(const wchar_t* commandText = nullptr);         // 0x476020
std::vector<std::wstring> DISK_Protocols();                                     // 0x4754c0
const std::vector<std::string>& DISK_Hooks();
void DISK_AddHook(const char*);                                                 // 0x502170

// The shell operation is entirely host-owned. The file list has the two
// terminal NULs expected by SHFileOperationW and is borrowed for this call.
using DiskShellOperation = int (*)(unsigned operation, const wchar_t* files, unsigned flags);
int DISK_RequestDelete(const char* path, DiskShellOperation operation);         // 0x476190
} // namespace Moho
