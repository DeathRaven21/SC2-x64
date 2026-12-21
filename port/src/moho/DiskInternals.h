#pragma once
#include "Disk.h"
#include "ReadWriteLock.h"
#include "ZipArchive.h"
#include <map>
#include <mutex>

namespace Moho {
namespace disk {

struct State;
std::shared_ptr<State> Get();
std::string& Error();
gpg::MemBuffer<char> CopyLocal(const char* path);
gpg::MemBuffer<const char> MapLocal(const char* path);

bool StatLocal(const char* path, DiskFileInfo& out);
uint64_t ZipTime(uint16_t time, uint16_t date);

uint32_t DecodeIndex(const char* name);
std::string EncodeIndex(uint32_t index);
unsigned FindName(const std::vector<std::string>& names, const std::string& name);
struct CatalogEntry {
    uint32_t directory;
    std::string name;
    uint32_t flags, archive, member, size;
};
struct Catalog {
    std::vector<std::string> directories, archives;
    std::vector<CatalogEntry> files;
    std::vector<std::weak_ptr<DiskMount>> bindings;
};

struct Member {
    std::weak_ptr<DiskMount> mount;
    uint32_t index;
};
struct State {
    ReadWriteLock lock;
    std::map<std::string, std::weak_ptr<DiskMount>> mounts;
    std::map<std::string, Member> members;
    std::map<std::string, DiskFileInfo> status;
    std::unique_ptr<CVirtualFileSystem> vfs;
    std::string root;
    std::unique_ptr<Catalog> catalog;
    std::map<std::string, gpg::MemBuffer<char>> preloads;
};

} // namespace disk

class DiskMount {
public:
    explicit DiskMount(const std::string& path);
    ~DiskMount();
    std::weak_ptr<disk::State> owner;
    std::string path;
    std::mutex lock;
    ZipArchive archive;
};

} // namespace Moho
