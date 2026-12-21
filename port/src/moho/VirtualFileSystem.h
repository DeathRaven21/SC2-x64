#pragma once
#include "Disk.h"
#include "DiskPath.h"
#include "GraphicsFonts.h"

namespace Moho {

class CommandLine;
struct DiskSearchResult {
    std::string name;
    bool directory;
};
std::vector<DiskSearchResult> DISK_Find(const char* pattern);

struct DiskSearchServices {
    std::vector<DiskSearchResult> (*find)(const char*) = DISK_Find;
    const CommandLine* commandLine = nullptr;
    void (*addWatch)(const char*) = nullptr;
};

struct DiskSearchPath {
    std::string physical;
    std::string prefix = "/";
    DiskMountPtr archive;
};

class CVFSImpl final : public CVirtualFileSystem, public GraphicsFontFiles {
public:
    CVFSImpl(const DiskMappings& mappings, const char* base, DiskSearchServices = {});
    void Reset(const DiskMappings& mappings, const char* base) override;
    void AddSearchPath(const char* path, const std::string& prefix, bool directory,
                       const char* alias = "") override;
    std::string Resolve(const char* name, DiskFileInfo* info = nullptr) override;
    std::string ToVirtual(const char* name) override;
    bool GetInfo(const char* name, DiskFileInfo* info = nullptr) override;
    std::vector<std::string> List(const char* root, const char* pattern, bool recurse) override;
    std::vector<std::string> ListDirectories(const char* root) override;
    gpg::MemBuffer<char> Read(const char* path) override { return DISK_CopyFile(path); }
    const std::vector<DiskSearchPath>& Paths() const { return mPaths; }
private:
    void Expand(const DiskMapping& mapping, const disk::Path& base);
    void Add(const disk::Path&, const std::string&, bool, const disk::Path&);
    std::string ResolvePath(const std::string& name, DiskFileInfo* info);
    void DirectoryFiles(const std::string& local, const std::string& prefix,
                        const std::string& mask, bool recurse, std::vector<std::string>& out);
    DiskSearchServices mHost;
    std::vector<DiskSearchPath> mPaths;
};

std::unique_ptr<CVirtualFileSystem> DISK_CreateFileSystem(const DiskMappings&,
    const char* base, DiskSearchServices = {});                                 // 0x485120
} // namespace Moho
