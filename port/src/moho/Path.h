#pragma once
#include <string>

namespace Moho {

// 0x412420 .. 0x413910. The virtual file system distinguishes /game/path
// from both a drive path and a UNC path. Names here describe the routines.
bool PATH_IsVirtual(const char* path);                                    // 0x412420
int PATH_DriveNumber(const char* path);                                   // 0x4124c0
bool PATH_IsAbsolute(const char* path);                                   // 0x412500
bool PATH_HasDrive(const char* path);                                     // 0x412560
bool PATH_IsUNC(const char* path);                                        // 0x4125e0
std::string PATH_Resolve(const char* path, const char* base);             // 0x412620
const char* PATH_Extension(const char* path);                             // 0x412ad0
std::string PATH_DefaultExtension(const char* path, const char* ext);    // 0x412b10
std::string PATH_ChangeExtension(const char* path, const char* ext);     // 0x412c40
std::string PATH_Directory(const char* path, bool trailingSlash);         // 0x412d70

// Three CRT calls made by PATH_AbsoluteDirectory. Supplied by the platform
// or by the caller when a particular working directory is needed.
struct PathEnvironment {
    int (*getDrive)();
    std::string (*getCwd)();
    std::string (*getDriveCwd)(int);
};
const PathEnvironment& PATH_HostEnvironment();
std::string PATH_AbsoluteDirectory(const char* path,                     // 0x412f90
                                   const PathEnvironment& env = PATH_HostEnvironment());

std::string PATH_FileName(const char* path, bool stripExtension);        // 0x413210
bool PATH_MatchesAny(const char* name, const char* masks);               // 0x413300
bool PATH_Matches(const char* name, const char* mask);                   // 0x4133d0
std::string PATH_Normalize(const char* path, bool* resolved = nullptr);  // 0x413470
std::string PATH_DiskError(int code);                                    // 0x413910

} // namespace Moho
