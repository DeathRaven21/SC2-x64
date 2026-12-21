#include "Path.h"
#include "gpg/Str.h"
#include <cstring>
#include <vector>

namespace Moho {
namespace {
constexpr auto missing = std::string::npos;
bool Empty(const char* path) { return !path || !*path; }
bool Slash(char c) { return c == '/' || c == '\\'; }
std::string Slashes(const char* path) {
    std::string s(path);
    gpg::STR_Replace(&s, "\\", "/");
    return s;
}
char Lower(char c) { return c >= 'A' && c <= 'Z' ? char(c + ('a' - 'A')) : c; }
} // namespace

bool PATH_IsVirtual(const char* path) {
    return path && path[0] == '/' && path[1] != '/' && !std::strchr(path, ':');
}

int PATH_DriveNumber(const char* path) {
    if (!PATH_HasDrive(path)) return 0;
    const int c = static_cast<signed char>(*path);
    if (c >= 'A' && c <= 'Z') return c - 'A' + 1;
    if (c >= 'a' && c <= 'z') return c - 'a' + 1;
    return c;
}

bool PATH_IsAbsolute(const char* path) {
    if (Empty(path)) return false;
    if (PATH_IsUNC(path)) return true;
    if (PATH_HasDrive(path)) return path[1] && Slash(path[2]);
    return Slash(*path);
}

bool PATH_HasDrive(const char* path) {
    // The original tests for a colon anywhere in the string.
    return !Empty(path) && std::strchr(path, ':') != nullptr;
}

bool PATH_IsUNC(const char* path) {
    return path && Slash(path[0]) && path[1] == path[0];
}

std::string PATH_Resolve(const char* path, const char* base) {
    if (Empty(path) || Empty(base)) return {};
    std::string p = Slashes(path);
    std::string b = Slashes(base);
    const bool baseUNC = PATH_IsUNC(b.c_str());
    const bool baseDrive = PATH_HasDrive(b.c_str());
    const bool pathUNC = PATH_IsUNC(p.c_str());
    const bool pathDrive = PATH_HasDrive(p.c_str());
    if (!baseUNC && !baseDrive && b[0] != '/') return {};
    if ((pathUNC || pathDrive) && b[0] == '/' && !baseUNC) return {};
    if (baseUNC && p[0] == '/' && !pathUNC) return {};

    p = gpg::STR_ChopLast(p.c_str(), '/');
    b = gpg::STR_ChopLast(b.c_str(), '/');
    if (pathUNC || pathDrive) return p;
    std::string result;
    if (baseUNC || baseDrive) {
        result = b.substr(0, 2);
        b.erase(0, 2);
    }
    if (PATH_IsAbsolute(p.c_str())) return result + p;
    if (result.empty() && !PATH_IsAbsolute(b.c_str())) result += '/';
    return result + b + '/' + p;
}

const char* PATH_Extension(const char* path) {
    if (Empty(path)) return nullptr;
    for (const char* p = path + std::strlen(path); p != path; --p) {
        if (Slash(p[-1])) break;
        if (p[-1] == '.') return p;
    }
    return nullptr;
}

std::string PATH_DefaultExtension(const char* path, const char* ext) {
    if (Empty(path)) return {};
    std::string result(path);
    if (!PATH_Extension(path) && !Empty(ext)) {
        if (*ext != '.') result += '.';
        result += ext;
    }
    return result;
}

std::string PATH_ChangeExtension(const char* path, const char* ext) {
    if (Empty(path)) return {};
    const char* suffix = PATH_Extension(path);
    std::string result(path, suffix ? size_t(suffix - path - 1) : std::strlen(path));
    // Unlike DefaultExtension, this always inserts a period before ext.
    if (!Empty(ext)) {
        result += '.';
        result += ext;
    }
    return result;
}

std::string PATH_Directory(const char* path, bool trailingSlash) {
    if (Empty(path)) return {};
    std::string p = Slashes(path);
    const auto slash = p.rfind('/');
    if (slash == missing) return {};
    const auto colon = p.find(':');
    const auto dot = p.rfind('.');
    // Only a dot after the final slash identifies a leaf as a file.
    if (dot != missing && dot > slash) {
        const bool root = colon != missing && slash == colon + 1;
        return p.substr(0, slash + (root || trailingSlash));
    }
    if (trailingSlash) {
        if (slash != p.size() - 1) p += '/';
    } else if (slash == p.size() - 1 && !(slash == 2 && colon != missing)) {
        p.pop_back();
    }
    return p;
}

std::string PATH_AbsoluteDirectory(const char* path, const PathEnvironment& env) {
    if (Empty(path) || PATH_IsVirtual(path)) return {};
    std::string p = Slashes(path);
    const bool unc = PATH_IsUNC(path);
    if (!PATH_HasDrive(path) && !unc) {
        if (p[0] == '/') p = gpg::STR_Printf("%c:%s", env.getDrive() + 'a' - 1, p.c_str());
        else p = env.getCwd() + '/' + p;
    } else if (p.size() <= 2) {
        p = env.getDriveCwd(PATH_DriveNumber(path));
    } else if (p[2] != '/' && !unc) {
        p = env.getDriveCwd(PATH_DriveNumber(path)) + '/' + p.substr(2);
    }
    return PATH_Directory(p.c_str(), false);
}

std::string PATH_FileName(const char* path, bool stripExtension) {
    if (Empty(path)) return {};
    const char* file = path;
    for (const char* p = path; *p; ++p) if (Slash(*p)) file = p + 1;
    const char* dot = stripExtension ? std::strrchr(file, '.') : nullptr;
    return dot ? std::string(file, dot) : std::string(file);
}

bool PATH_MatchesAny(const char* name, const char* masks) {
    if (Empty(name) || Empty(masks)) return false;
    std::string text(name);
    if (text.find('.') == missing) text += '.';
    const char* end;
    do {
        end = std::strchr(masks, ';');
        if (!end) return PATH_Matches(text.c_str(), masks);
        if (PATH_Matches(text.c_str(), std::string(masks, end).c_str())) return true;
        masks = end + 1;
    } while (*masks);
    return false;
}

bool PATH_Matches(const char* name, const char* mask) {
    if (!*mask) return !*name;
    if (*mask == '*') {
        if (PATH_Matches(name, mask + 1)) return true;
        return *name && PATH_Matches(name + 1, mask);
    }
    if (!*name || (*mask != '?' && Lower(*name) != Lower(*mask))) return false;
    return PATH_Matches(name + 1, mask + 1);
}

std::string PATH_Normalize(const char* path, bool* resolved) {
    if (Empty(path)) return {};
    if (resolved) *resolved = true;
    std::string p = Slashes(path);
    const bool unc = PATH_IsUNC(path);
    const bool drive = PATH_HasDrive(path);
    const bool rooted = p[0] == '/' && !unc;
    const bool absoluteDrive = drive && p.size() > 2 && p[2] == '/';
    std::string result = unc || drive ? p.substr(0, 2) : "";
    std::vector<std::string> parts;
    size_t start = result.size();
    while (start < p.size()) {
        const size_t end = p.find('/', start);
        auto part = p.substr(start, end - start);
        if (part == "..") {
            // A second ".." can remove a previously retained one. The
            // flag stays false once an unresolved parent was encountered.
            if (!parts.empty()) parts.pop_back();
            else if (!rooted && !absoluteDrive) {
                parts.push_back(part);
                if (resolved) *resolved = false;
            }
        } else if (!part.empty() && part != ".") {
            parts.push_back(part);
        }
        if (end == missing) break;
        start = end + 1;
    }
    if (rooted || drive) result += '/';
    for (size_t i = 0; i < parts.size(); ++i) {
        result += parts[i];
        if (i + 1 < parts.size() || PATH_HasDrive(parts[i].c_str())) result += '/';
    }
    return result;
}

std::string PATH_DiskError(int code) {
    switch (code) {
    case 2:  return "File not found";
    case 13: return "Access denied";
    case 17: return "Path already exists";
    case 22: return "Invalid characters in file name";
    case 24: return "Too many open files.";
    default: return "Unknown disk error";
    }
}

} // namespace Moho
