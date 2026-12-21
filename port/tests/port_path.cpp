#include "../src/moho/Path.h"
#include "path_env.h"
#include <cstdio>

static void Inspect(const char*, const char*, const char*, const char*, int);
#include "path_script.inc"

static void Inspect(const char* path, const char* base, const char* ext, const char* mask, int error) {
    using namespace Moho;
    const auto* suffix = PATH_Extension(path);
    const bool matches = path && mask && PATH_Matches(path, mask);
    std::printf("%d %d %d %d %d %d %d %d ", PATH_IsVirtual(path), PATH_DriveNumber(path),
                PATH_IsAbsolute(path), PATH_HasDrive(path), PATH_IsUNC(path),
                suffix ? int(suffix - path) : -1, matches, PATH_MatchesAny(path, mask));
    Text(PATH_Resolve(path, base));
    Text(PATH_DefaultExtension(path, ext));
    Text(PATH_ChangeExtension(path, ext));
    for (bool flag : {false, true}) {
        Text(PATH_Directory(path, flag));
        Text(PATH_FileName(path, flag));
    }
    const PathEnvironment env{TestDrive, TestCwd, TestDriveCwd};
    Text(PATH_AbsoluteDirectory(path, env));
    bool resolved = false;
    Text(PATH_Normalize(path, &resolved));
    std::printf("%d ", resolved);
    Text(PATH_Normalize(path));
    Text(PATH_DiskError(error));
}

int main(int argc, char** argv) {
    // Exercise the three real CRT adapters on the working drive only.
    // No files or directories are created by these calls.
    const auto& host = Moho::PATH_HostEnvironment();
    const auto cwd = host.getCwd();
    const auto current = host.getDrive();
    if (!cwd.empty() && current > 0 && current <= 26) {
        const std::string expected = Moho::PATH_Directory((cwd + "/maps/level.scmap").c_str(), false);
        if (Moho::PATH_AbsoluteDirectory("maps/level.scmap") != expected) return 3;
        const std::string drive(1, static_cast<char>('a' + current - 1));
        if (Moho::PATH_AbsoluteDirectory("\\maps\\level.scmap") != drive + ":/maps") return 4;
        if (Moho::PATH_AbsoluteDirectory((drive + ":maps/level.scmap").c_str()) != expected) return 5;
    }
    return Run(argc > 1 ? std::atoi(argv[1]) : 16384);
}
