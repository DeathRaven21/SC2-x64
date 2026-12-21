#include "DiskInternals.h"
#include "DiskBdf.h"
#include "DiskPath.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cstring>
#include <shared_mutex>

namespace Moho {
namespace disk {
namespace {

// toc.win.bdf, version 1. One section contains all three tables and their
// strings. Resolve each 32-bit pointer slot before copying to native values.
struct CatalogReader {
    const gpg::Bdf& file;
    const uint8_t* data;
    unsigned size;

    uint32_t Word(unsigned offset) const {
        uint32_t value;
        std::memcpy(&value,data+offset,4);
        return value;
    }

    bool Table(unsigned slot, unsigned width, unsigned count, unsigned& start) const {
        auto p = file.Resolve(0,slot);
        if (!p) return count==0;
        start = unsigned(p-data);
        return start<=size && count<=(size-start)/width;
    }

    bool Text(unsigned slot,std::string& out) const {
        auto p = file.Resolve(0,slot);
        if (!p || p>=data+size) return false;
        auto end = static_cast<const uint8_t*>(std::memchr(p,0,size-size_t(p-data)));
        if (!end) return false;
        out.assign(reinterpret_cast<const char*>(p),size_t(end-p));
        return true;
    }

    bool Names(unsigned offset, std::vector<std::string>& out) const {
        unsigned count = Word(offset), start = 0;
        if (!Table(offset+4,4,count,start)) return false;
        out.resize(count);
        for (auto& name:out) {
            if (!Text(start,name)) return false;
            start += 4;
        }
        return true;
    }

    bool Decode(Catalog& out) const {
        if (size<28 || Word(0)!=1 || !Names(4,out.directories) || !Names(12,out.archives)) return false;
        unsigned count = Word(20), start = 0;
        if (!Table(24,24,count,start)) return false;
        out.files.resize(count);
        for (auto& entry:out.files) {
            entry.directory = Word(start);
            if (entry.directory>=out.directories.size() || !Text(start+4,entry.name)) return false;
            entry.flags = Word(start+8);
            entry.archive = Word(start+12);
            if (entry.archive!=~0u && entry.archive>=out.archives.size()) return false;
            entry.member = Word(start+16);
            entry.size = Word(start+20);
            start += 24;
        }
        out.bindings.resize(out.archives.size());
        return true;
    }
};

template<class Table, class Test>
unsigned Find(const Table& table, Test compare) {
    size_t first=0, last=table.size();
    while (first<last) {
        size_t middle = first + (last-first)/2;
        int order = compare(table[middle]);
        if (!order) return unsigned(middle);
        if (order<0) first = middle+1;
        else last = middle;
    }
    return ~0u;
}

const char* Split(const char* path, std::string& directory) {                   // 0x471bb0
    if (*path!='/' && *path!='\\') return path;
    // The x86 scan stops at the first dot before walking back to the
    // preceding separator. A slash in the remaining name is preserved.
    const char* end = path;
    while (*end && *end!='.') ++end;
    while (end!=path && *end!='/' && *end!='\\') --end;
    if (end==path) return path;
    directory.assign(path+1,end);
    std::replace(directory.begin(),directory.end(),'\\','/');
    return end+1;
}

unsigned Lookup(const Catalog& catalog, const char* path) {                     // 0x471c50
    std::string directory;
    auto name = Split(path,directory);
    unsigned dir = directory.empty() ? 0 : FindName(catalog.directories,directory);
    if (dir==~0u || !*name) return ~0u;
    return Find(catalog.files,[&](const CatalogEntry& entry) {                // 0x471ad0
        if (entry.directory!=dir) return entry.directory<dir ? -1 : 1;
        return entry.name.compare(name);
    });
}

std::string VirtualPath(const Catalog& toc, const CatalogEntry& file) {
    return "/" + toc.directories[file.directory] + "/" + file.name;
}

std::string PhysicalPath(const State& state, const CatalogEntry& file) {        // 0x471cb0
    auto result = state.root + state.catalog->directories[file.directory] + "/";
    auto name = file.name;
    if (file.flags&1) {
        const size_t dot = name.rfind('.');
        name.insert(dot==std::string::npos ? 0 : dot,".win");
    }
    result += name;
    std::replace(result.begin(),result.end(),'/','\\');
    return result;
}

} // namespace

unsigned FindName(const std::vector<std::string>& names, const std::string& name) { // 0x471990
    if (name.empty()) return ~0u;
    return Find(names,[&](const std::string& entry) { return entry.compare(name); });
}
} // namespace disk

bool DISK_LoadCatalog(const char* directory, bool setRoot) {                    // 0x471dd0
    auto root = DISK_Normalize(disk::Path(directory).Normalized().Windows().c_str());
    if (!gpg::STR_EndsWith(root.c_str(),"\\")) root += '\\';
    auto s = disk::Get();
    if (setRoot) {
        std::unique_lock guard(s->lock);
        if (!s->catalog) s->root = root;
    }
    BasicBDFLoadInterface io;
    gpg::Bdf bdf(io);
    if (DISK_LoadBdf(bdf,(root+"toc.win.bdf").c_str())!=gpg::Bdf::Ok || !bdf.Count()) return false;
    auto catalog = std::make_unique<disk::Catalog>();
    if (!disk::CatalogReader{bdf,bdf.Data(0),bdf.Size(0)}.Decode(*catalog)) return false;
    std::unique_lock guard(s->lock);
    if (setRoot) s->root = std::move(root);
    // Existing external mount references remain valid. The new table
    // starts with no archive bindings, as in the original reload path.
    s->catalog = std::move(catalog);
    return true;
}

bool DISK_HasCatalog() {
    auto s = disk::Get();
    std::shared_lock guard(s->lock);
    return bool(s->catalog);
}

std::string DISK_ResolveCatalog(const char* path) {                             // 0x4721c0
    auto s = disk::Get();
    std::shared_lock guard(s->lock);
    if (!s->catalog) return {};
    unsigned index = disk::Lookup(*s->catalog,path);
    if (index==~0u) return {};
    const auto& entry = s->catalog->files[index];
    if (entry.archive==~0u) return disk::PhysicalPath(*s,entry);
    return "#" + disk::EncodeIndex(index) + "[" + path + "]";
}

std::string DISK_CatalogName(const char* path) {                                // 0x472150
    auto s = disk::Get();
    std::shared_lock guard(s->lock);
    unsigned index = disk::DecodeIndex(path);
    if (!s->catalog || index>=s->catalog->files.size()) return {};
    return disk::VirtualPath(*s->catalog,s->catalog->files[index]);
}

bool DISK_CatalogInfo(const char* path, DiskFileInfo* info) {                    // 0x472380
    auto s = disk::Get();
    std::shared_lock guard(s->lock);
    if (!s->catalog) return false;
    unsigned index = disk::Lookup(*s->catalog,path);
    if (index==~0u) return false;
    const auto& entry = s->catalog->files[index];
    if (info) *info = {entry.archive==~0u ? 0u : 6u, entry.size, 0};
    return true;
}

void DISK_ListCatalog(const char* directory, const char* pattern, bool recurse,
                      std::vector<std::string>& out) {                           // 0x4723f0
    auto s = disk::Get();
    std::shared_lock guard(s->lock);
    if (!s->catalog) return;
    auto root = gpg::STR_ToLower(directory);
    std::replace(root.begin(),root.end(),'\\','/');
    if (!root.empty() && root.front()=='/') root.erase(0,1);
    if (!root.empty() && root.back()=='/') root.pop_back();
    auto mask = gpg::STR_ToLower(pattern);
    const auto& toc = *s->catalog;
    unsigned dir = disk::FindName(toc.directories,root);
    if (dir==~0u) return;
    for (const auto& file:toc.files) {
        if (file.directory<dir) continue;
        // Recursive listing uses a prefix comparison, with no extra slash.
        if (file.directory!=dir &&
            (!recurse || std::strncmp(toc.directories[file.directory].c_str(),root.c_str(),root.size()))) break;
        if (gpg::STR_WildMatch(file.name.c_str(),mask.c_str())==1)
            out.push_back(disk::VirtualPath(toc,file));
    }
}
} // namespace Moho
