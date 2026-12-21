#include "../moho/Path.h"
#include <direct.h>

namespace Moho {
namespace {

std::string CurrentDirectory() {
    char path[260];
    return _getcwd(path, sizeof(path)) ? path : "";
}

std::string DriveDirectory(int drive) {
    if (drive < 0 || drive > 26) return {};
    char path[260];
    return _getdcwd(drive, path, sizeof(path)) ? path : "";
}

} // namespace

const PathEnvironment& PATH_HostEnvironment() {
    static const PathEnvironment env{_getdrive, CurrentDirectory, DriveDirectory};
    return env;
}

} // namespace Moho
