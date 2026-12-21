#pragma once
#include <string>
#include <vector>

namespace Moho::disk {

// Filesystem path rules used when loading the disk catalog. These are the
// historical Win32 Boost rules, distinct from the engine's PATH_* helpers.
class Path {
public:
    Path() = default;
    explicit Path(const char* text) { Append(text); }
    void Append(const char* text);
    const std::string& Generic() const { return mValue; }
    std::string Windows() const;
    std::string RootName() const;
    bool HasRootDirectory() const { return RootPosition() != std::string::npos; }
    bool Complete() const { return !RootName().empty() && HasRootDirectory(); }
    std::string Filename() const;
    Path Parent() const;
    std::vector<std::string> Parts() const;
    Path Normalized() const;
private:
    size_t RootPosition() const;
    size_t FilenamePosition(size_t length) const;
    bool TrailingSeparator(size_t pos) const;
    std::string First(size_t& pos) const;
    std::string mValue;
};
Path Complete(const Path& name, const Path& base);
} // namespace Moho::disk
