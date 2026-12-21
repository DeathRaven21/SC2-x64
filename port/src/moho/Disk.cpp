#include "DiskInternals.h"
#include "Path.h"
#include "gpg/FileStream.h"
#include "gpg/MemBufferStream.h"
#include "gpg/Str.h"
#include <algorithm>
#include <shared_mutex>

namespace Moho {
namespace disk {

// The original publishes the process-wide disk at 0x18ca488. Mounts can
// outlive that object during shutdown, so use a weak back reference.
std::shared_ptr<State> Get() {                                                 // 0x470f20, 0x470f80
    static auto state = std::make_shared<State>();
    return state;
}

std::string& Error() {                                                         // 0x470eb0, 0x4716c0
    thread_local std::string message;
    return message;
}

std::string EncodeIndex(uint32_t index) {                                      // 0x471820
    std::string result(8, '0');
    for (int n = 7; n >= 0; --n, index >>= 4)
        result[n] = "0123456789abcdef"[index & 15];
    return result;
}

uint32_t DecodeIndex(const char* name) {                                       // 0x4718c0
    if (*name != '#') return ~0u;
    uint32_t index = 0;
    for (unsigned n = 1; n <= 8; ++n) {
        const int c = int8_t(name[n]);
        if (!c) return ~0u;
        // The original expects lower case. It does not validate or mask
        // each digit, and ignores any suffix after those eight bytes.
        index = (index << 4) | uint32_t(c - (c > '9' ? 0x57 : 0x30));
    }
    return index;
}

static bool BindArchive(State& s, const DiskMountPtr& mount, const std::string& alias) {
    if (!s.catalog || (mount->path.compare(0, s.root.size(), s.root) &&
                       alias.compare(0, s.root.size(), s.root))) return false;
    const auto& source = alias.empty() ? mount->path : alias;
    if (source.size() <= s.root.size()) return false;
    auto name = source.substr(s.root.size());
    unsigned index = FindName(s.catalog->archives,name);
    if (index==~0u) return false;
    s.catalog->bindings[index] = mount;
    return true;
}

static DiskMountPtr FindMount(State& s, const std::string& path) {
    auto i = s.mounts.find(path);
    return i == s.mounts.end() ? nullptr : i->second.lock();
}

static gpg::MemBuffer<char> Cached(State& s, const std::string& key) {          // 0x472830
    std::unique_lock guard(s.lock);
    auto i = s.preloads.find(key);
    if (i == s.preloads.end()) return {};
    if (!i->second.Size()) i->second = CopyLocal(key.c_str());
    return i->second;
}

// A mounted archive can itself live inside an archive. Retain the mount
// while reading the member but drop the disk lock before reopening its
// backing stream. Protect the ZIP's lazy offsets and weak buffer cache.
template<class FromZip, class FromCache, class FromDisk>
static auto Read(const char* path, FromZip fromZip, FromCache fromCache, FromDisk fromDisk) {
    auto s = Get();
    DiskMountPtr mount;
    uint32_t member = 0;
    std::shared_lock guard(s->lock);
    uint32_t index = DecodeIndex(path);
    if (s->catalog && index < s->catalog->files.size()) {
        const auto& record = s->catalog->files[index];
        if (record.archive < s->catalog->bindings.size())
            mount = s->catalog->bindings[record.archive].lock();
        member = record.member;
    }
    if (!mount) {
        auto key = DISK_Normalize(path);
        guard.unlock();
        auto bytes = Cached(*s, key);
        if (bytes.Size()) return fromCache(bytes);
        guard.lock();
        auto i = s->members.find(key);
        if (i == s->members.end() || !(mount = i->second.mount.lock()))
            return fromDisk(key.c_str());
        member = i->second.index;
    }
    guard.unlock();
    std::lock_guard zipGuard(mount->lock);
    return fromZip(mount->archive, member);
}
} // namespace disk

void DISK_SetFileSystem(std::unique_ptr<CVirtualFileSystem> fs) {
    disk::Get()->vfs = std::move(fs);
}
CVirtualFileSystem* DISK_GetFileSystem() { return disk::Get()->vfs.get(); }
std::string DISK_LastError() { return disk::Error(); }
void DISK_SetError(int code) { disk::Error() = PATH_DiskError(code); }

std::string DISK_Normalize(const char* path) {
    auto result = gpg::STR_ToLower(path);
    std::replace(result.begin(), result.end(), '/', '\\');
    return result;
}

DiskMount::DiskMount(const std::string& normalized)
    : path(normalized), archive(path, [](const char* name) -> ZipArchive::StreamPtr {
        return DISK_Open(name);
    }) {}

DiskMount::~DiskMount() {                                                      // 0x473600, 0x473760
    auto s = owner.lock();
    if (!s) return;
    std::unique_lock guard(s->lock);
    // A concurrent mount can replace an expired weak entry before we get
    // the write lock. Never remove a new mount's entries on that path.
    auto i = s->mounts.find(path);
    if (i != s->mounts.end() && i->second.expired()) s->mounts.erase(i);
    if (s->catalog)
        for (auto& ref : s->catalog->bindings)
            if (ref.expired()) ref.reset();
    for (auto i = s->members.begin(); i != s->members.end();) {
        if (i->second.mount.expired()) i = s->members.erase(i);
        else ++i;
    }
}

DiskMountPtr DISK_Mount(const char* path, const char* alias) {                  // 0x472c20
    auto s = disk::Get();
    auto key = DISK_Normalize(path);
    auto alternate = alias ? DISK_Normalize(alias) : std::string();
    {
        std::unique_lock guard(s->lock);
        if (auto existing = disk::FindMount(*s, key)) return existing;
    }
    auto mount = std::make_shared<DiskMount>(key);
    if (!mount->archive.Count()) return {};
    std::unique_lock guard(s->lock);
    if (auto existing = disk::FindMount(*s, key)) return existing;
    mount->owner = s;
    s->mounts[key] = mount;
    if (disk::BindArchive(*s, mount, alternate)) return mount;
    if (key.empty() || key.back() != '\\') key += '\\';
    for (unsigned n = 0; n < mount->archive.Count(); ++n) {
        const auto& name = mount->archive.Header(n).name;
        if (name.empty() || name.back() == '/') continue;
        auto [i, added] = s->members.try_emplace(key + DISK_Normalize(name.c_str()), disk::Member{mount,n});
        if (!added && i->second.mount.expired()) i->second = {mount,n};
    }
    return mount;
}

std::unique_ptr<gpg::Stream> DISK_OpenWrite(const char* path) {
    return std::make_unique<gpg::FileStream>(path,gpg::Stream::ModeSend,0);
}

std::unique_ptr<gpg::Stream> DISK_Open(const char* path) {                     // 0x473cf0
    return disk::Read(path,
        [](ZipArchive& zip, unsigned n) { return zip.Open(n); },
        [](const auto& bytes) -> std::unique_ptr<gpg::Stream> {
            return std::make_unique<gpg::MemBufferStream>(bytes, unsigned(bytes.Size()));
        },
        [](const char* name) -> std::unique_ptr<gpg::Stream> {
            return std::make_unique<gpg::FileStream>(name, gpg::Stream::ModeReceive, 0xb);
        });
}

gpg::MemBuffer<char> DISK_CopyFile(const char* path) {                          // 0x474040
    return disk::Read(path,
        [](ZipArchive& zip, unsigned n) { return zip.Copy(n); },
        [](const auto& bytes) { return bytes; }, disk::CopyLocal);
}

gpg::MemBuffer<const char> DISK_ReadFile(const char* path) {                    // 0x474310
    return disk::Read(path,
        [](ZipArchive& zip, unsigned n) { return zip.Read(n); },
        [](const auto& bytes) { return gpg::MemBuffer<const char>(bytes); }, disk::MapLocal);
}

void DISK_RegisterPreload(const char* name) {
    auto s = disk::Get();
    if (!s->vfs) return;
    auto key = s->vfs->Resolve(name, nullptr);
    if (!key.empty()) {                                                        // 0x472720
        std::unique_lock guard(s->lock);
        s->preloads.try_emplace(key);
    }
}

void DISK_Preload(const char* name) {
    DISK_RegisterPreload(name);
    auto s = disk::Get();
    if (!s->vfs) return;
    auto key = s->vfs->Resolve(name, nullptr);
    if (!key.empty()) DISK_CopyFile(key.c_str());
}

void DISK_Evict(const char* name) {
    auto s = disk::Get();
    if (!s->vfs) return;
    auto key = s->vfs->Resolve(name, nullptr);
    if (key.empty()) return;
    std::unique_lock guard(s->lock);                                           // 0x472b30
    s->preloads.erase(key);
}

void DISK_ClearPreloads() {                                                    // 0x472a30
    auto s = disk::Get();
    std::unique_lock guard(s->lock);
    s->preloads.clear();
}

} // namespace Moho
