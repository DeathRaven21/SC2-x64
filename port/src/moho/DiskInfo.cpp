#include "DiskInternals.h"
#include "Path.h"
#include <shared_mutex>

namespace Moho {

uint64_t ZipArchive::FileTime(unsigned index) const {                           // 0x48a090
    const auto& h=Header(index);
    return disk::ZipTime(h.time,h.date);
}

namespace disk {
static bool Query(const char* path, DiskFileInfo* info, bool archivesOnly) {     // 0x473930
    auto key = DISK_Normalize(path);
    auto s = Get();
    std::shared_lock guard(s->lock);
    auto member = s->members.find(key);
    if (member!=s->members.end()) {
        auto mount = member->second.mount.lock();
        if (mount) {
            unsigned index = member->second.index;
            guard.unlock();
            if (info) {
                const auto& zip = mount->archive;
                *info = {6,zip.Size(index),zip.FileTime(index)};
            }
            return true;
        }
    }
    if (archivesOnly) return false;
    auto found = s->status.find(key);
    if (found!=s->status.end()) {
        if (info) *info = found->second;
        return found->second.fileTime!=0;
    }
    guard.unlock();
    DiskFileInfo entry{};
    if (StatLocal(key.c_str(),entry)) {
        std::unique_lock lock(s->lock);
        s->status[key] = entry;
    }
    if (info) *info = entry;
    return entry.fileTime!=0;
}
} // namespace disk

bool DISK_GetInfo(const char* path, DiskFileInfo* info, bool archivesOnly, bool tryPlatform) {
    if (disk::Query(path,info,archivesOnly)) return true;                       // 0x4737d0
    if (!tryPlatform) return false;
    auto extension = PATH_Extension(path);
    if (!extension || !*extension) return false;
    auto alternate = PATH_ChangeExtension(path,(std::string("win.")+extension).c_str());
    return disk::Query(alternate.c_str(),info,archivesOnly);
}

void DISK_Invalidate(const char* path) {                                        // 0x473c60
    auto key = DISK_Normalize(path);
    auto s = disk::Get();
    std::unique_lock guard(s->lock);
    s->status.erase(key);
}
} // namespace Moho
