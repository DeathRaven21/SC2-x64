#include "StockGameData.h"
#include "DiskBootstrap.h"
#include "DiskInternals.h"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <shared_mutex>
#include <stdexcept>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wincrypt.h>

namespace Moho {
namespace {
namespace fs=std::filesystem;
using Matches=std::vector<DiskSearchResult>;
using Bytes=gpg::MemBuffer<const char>;

void Need(bool ok,const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}

// The supplied working copy has the untouched PC startup script, Lua
// and textures under .old names alongside an expanded mod installation.
// Also accept the same stock bytes under their original filenames.
fs::path StockFile(fs::path file) {
    auto backup=file;
    backup.replace_extension(".old");
    if (fs::is_regular_file(fs::symlink_status(backup))) return backup;
    return file;
}

Bytes Verified(const fs::path& file,std::size_t expected,const char* digest) {
    auto error="Expected the stock "+file.filename().string();
    Need(fs::is_regular_file(fs::symlink_status(file)) && fs::file_size(file)==expected,error);
    auto bytes=DISK_CopyFile(file.string().c_str());
    Need(bytes.mBegin && bytes.Size()==expected,error);
    HCRYPTPROV provider{};
    HCRYPTHASH hash{};
    BYTE data[32];
    DWORD length=sizeof(data);
    bool ok=CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) &&
            CryptCreateHash(provider,CALG_SHA_256,0,0,&hash) &&
            CryptHashData(hash,reinterpret_cast<const BYTE*>(bytes.mBegin),DWORD(bytes.Size()),0) &&
            CryptGetHashParam(hash,HP_HASHVAL,data,&length,0) && length==sizeof(data);
    if (hash) CryptDestroyHash(hash);
    if (provider) CryptReleaseContext(provider,0);
    Need(ok,"Could not check the game revision");
    const char hex[]="0123456789abcdef";
    for (auto byte:data) {
        if (hex[byte>>4]!=*digest++ || hex[byte&15]!=*digest++) throw std::runtime_error(error);
    }
    return bytes;
}

Bytes Initial(const char* path) {
    return Verified(path,1136,"ba6c2ec49ff41bbee0a3c0aa547f09dd65413ab29361207fbc024c61a37346c3");
}

// The original catalog identifies entries by package name and ZIP index.
// Keep the archive aliases alive until the search path has taken ownership.
struct Startup {
    fs::path data;
    std::vector<DiskMountPtr> aliases;
    unsigned requested=0;
    static inline thread_local Startup* active=nullptr;

    explicit Startup(const fs::path& root) : data(root/"gamedata") { active=this; }
    ~Startup() { active=nullptr; }
    static Matches Files(const char* pattern) {
        Matches entries;
        if (!active || _stricmp(pattern,(active->data/"*.scd").string().c_str())) return entries;
        Need(DISK_HasCatalog(),"Missing the PC file index");
        for (auto* file:{"bp","effects","env","fonts","loc_US","lua","maps","meshes","projectiles",
                         "props","textures","ui","units","z_diff1","z_dlc1","z_dlc1_map_shared","z_lua_dlc1"}) {
            auto logical=active->data/(std::string(file)+".scd");
            auto physical=logical;
            if (std::strcmp(file,"lua")==0 || std::strcmp(file,"textures")==0)
                physical=StockFile(logical);
            if (!fs::is_regular_file(fs::symlink_status(physical))) {
                if (file[0]=='z') continue;
                throw std::runtime_error("Missing "+logical.filename().string());
            }
            if (std::strcmp(file,"lua")==0)
                Verified(physical,4585717,"90949b9be6d488941e95c8316931e13424588ecd2d39bf051f907497c91e3e9a");
            if (std::strcmp(file,"z_lua_dlc1")==0)
                Verified(physical,2147651,"8086c46a97599844888dd81e0827ce02c69aea0431c4a1e610287a280a5d2967");
            if (physical!=logical) {
                auto mount=DISK_Mount(physical.string().c_str(),logical.string().c_str());
                Need(bool(mount),"Could not mount "+physical.filename().string());
                active->aliases.push_back(std::move(mount));
            }
            entries.push_back({physical.filename().string(),false});
        }
        active->requested=unsigned(entries.size());
        return entries;
    }
};

unsigned CheckCatalog(unsigned packages) {
    auto state=disk::Get();
    std::shared_lock lock(state->lock);
    auto& toc=*state->catalog;
    std::vector<DiskMountPtr> bound;
    unsigned count=0,checked=0;
    for (auto& slot:toc.bindings) {
        bound.push_back(slot.lock());
        if (bound.back()) ++count;
    }
    Need(count==packages,"Package missing from the stock file index");
    for (const auto& file:toc.files) {
        if (file.archive==~0u || !bound[file.archive]) continue;
        const auto& zip=bound[file.archive]->archive;
        auto name=file.name;
        if (file.flags&1) name.insert(name.rfind('.'),".win");
        auto path=toc.directories[file.directory]+"/"+name;
        if (file.member<zip.Count()) {
            auto& member=zip.Header(file.member);
            auto actual=member.name;
            std::replace(actual.begin(),actual.end(),'\\','/');
            if (member.size==file.size && !_stricmp(actual.c_str(),path.c_str())) {
                ++checked;
                continue;
            }
        }
        throw std::runtime_error("File index mismatch in "+toc.archives[file.archive]+" at "+path);
    }
    return checked;
}
} // namespace

StockGameData::StockGameData(const std::string& directory) {
    Need(!current && !DISK_GetFileSystem() && !DISK_HasCatalog(),"Game data must be mounted at startup");
    auto root=fs::canonical(directory);
    auto bin=root/"bin";
    auto init=StockFile(bin/"GameDataPath.lua");
    Verified(root/"toc.win.bdf",444992,"cdf78bcf66a88368db4517edf0a1e42b9c55e017f2a3e22b563179f78c3dbe4c");
    Startup paths(root);
    DiskBootstrapServices host;
    host.read=Initial;
    // Keep the local preview independent of installed maps and personal
    // folders. Only the verified PC script and its package wildcard run.
    host.folder=[](unsigned)->std::wstring { return L"local"; };
    host.directory=[](const char*)->Matches { return {}; };
    host.search.find=Startup::Files;
    try {
        Need(DISK_Initialize(init.filename().string(),bin.string().c_str(),host),"PC game data startup");
        auto* fs=dynamic_cast<CVFSImpl*>(DISK_GetFileSystem());
        Need(fs && paths.requested && fs->Paths().size()==paths.requested,"Missing game data archive");
        checked=CheckCatalog(paths.requested);
        files=std::make_unique<CVFSImpl>(*fs);
        current=files.get();
    } catch (...) {
        DISK_SetFileSystem({});
        throw;
    }
}
StockGameData::~StockGameData() {
    current=nullptr;
    DISK_SetFileSystem({});
}
} // namespace Moho
