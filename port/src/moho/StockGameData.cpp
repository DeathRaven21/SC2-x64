#include "StockGameData.h"
#include "DiskBootstrap.h"
#include "DiskInternals.h"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <cstdint>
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

// Language archives named by the PC catalog, in fallback order.
// The index also lists packages the user did not install.
std::string InstalledLanguage(const fs::path& data,const std::string& requested) {
    std::string first;
    for (const char* code:{"us","fr","it","de","es","ru","pl","jp","ja","cz","cn","kr","star"}) {
        auto file=data/(std::string("loc_")+code+".scd");
        if (!fs::is_regular_file(fs::symlink_status(file))) continue;
        if (requested.empty() || !_stricmp(code,requested.c_str())) return code;
        if (first.empty()) first=code;
    }
    if (!first.empty())
        throw std::runtime_error("The requested language is not installed. Remove /language to use loc_"+first+".scd.");
    throw std::runtime_error("No supported language pack in gamedata. Install a game language and verify the game files. Expected an installed loc_*.scd.");
}

Bytes Initial(const char* path) {
    return Verified(path,1136,"ba6c2ec49ff41bbee0a3c0aa547f09dd65413ab29361207fbc024c61a37346c3");
}

// The original catalog identifies entries by package name and ZIP index.
// Keep the archive aliases alive until the search path has taken ownership.
struct Startup {
    fs::path data;
    std::string pack;
    std::vector<DiskMountPtr> aliases;
    unsigned requested=0;
    static inline thread_local Startup* active=nullptr;

    Startup(const fs::path& root,const std::string& language) : data(root/"gamedata"),pack("loc_"+language) { active=this; }
    ~Startup() { active=nullptr; }
    static Matches Files(const char* pattern) {
        Matches entries;
        if (!active || _stricmp(pattern,(active->data/"*.scd").string().c_str())) return entries;
        Need(DISK_HasCatalog(),"Could not read toc.win.bdf. Verify the game files in Steam.");
        for (auto* file:{"bp","effects","env","fonts",active->pack.c_str(),"lua","maps","meshes","projectiles",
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

// The TOC is metadata. Its compression and installed languages can vary.
// Limit the BDF allocations before loading it, then verify the actual package
// directories and members. Executable scripts still use their release hashes.
void CheckIndexHeader(const fs::path& file) {
    constexpr auto error="Invalid toc.win.bdf. Verify the game files in Steam and keep the original index.";
    Need(fs::is_regular_file(fs::symlink_status(file)),"Missing toc.win.bdf in the game folder.");
    auto size=fs::file_size(file);
    Need(size>=64 && size<=16*1024*1024,error);
    std::ifstream in(file,std::ios::binary);
    std::uint32_t h[8]{};
    Need(bool(in.read(reinterpret_cast<char*>(h),sizeof h)),"Cannot read toc.win.bdf. Check file permissions.");
    Need(!std::memcmp(h,"MFDB",4) && h[1]==7 && h[7]==1 && h[4] && h[5]>=28 &&
         h[5]<=16*1024*1024 && h[6]<=h[5]/4,error);
    const auto payload=32+(((h[6]+1)*4+31)&~31u);
    Need(payload<=size && h[4]<=size-payload && size-payload-h[4]<32,error);
    std::uint32_t start=1;
    in.seekg(32+h[6]*4);
    Need(bool(in.read(reinterpret_cast<char*>(&start),sizeof start)) && start==0,error);
}

void CheckIndexNames(const disk::Catalog& toc) {
    constexpr auto error="Unexpected entry in toc.win.bdf. Verify the game files in Steam.";
    auto ordered=[](const auto& rows) {
        return std::adjacent_find(rows.begin(),rows.end(),[](const auto& a,const auto& b) {
            return a>=b;
        })==rows.end();
    };
    Need(!toc.directories.empty() && toc.directories.front().empty() &&
         ordered(toc.directories) && ordered(toc.archives),error);
    for (auto& dir:toc.directories)
        Need(dir.find("..")==std::string::npos && dir.find_first_of("\\:")==std::string::npos &&
             (dir.empty() || (dir.front()!='/' && dir.back()!='/')),error);
    for (auto& name:toc.archives)
        Need(name.compare(0,9,"gamedata\\")==0 && name.find_first_of("/\\:",9)==std::string::npos &&
             name.find("..")==std::string::npos,error);
    const disk::CatalogEntry* prior=nullptr;
    for (const auto& file:toc.files) {
        Need(!file.name.empty() && file.name.find_first_of("/\\:")==std::string::npos &&
             file.name.find("..")==std::string::npos && file.flags<=1 &&
             (!file.flags || file.name.rfind('.')!=std::string::npos),error);
        Need(!prior || prior->directory<file.directory ||
             (prior->directory==file.directory && prior->name<file.name),error);
        prior=&file;
        if (file.archive==~0u) {
            auto& dir=toc.directories[file.directory];
            auto root=dir.substr(0,dir.find('/'));
            Need(root=="movies" || root=="sounds" || root=="bin" || root=="gamedata",error);
        }
    }
}

unsigned CheckCatalog(unsigned packages,const std::string& language) {
    auto state=disk::Get();
    std::shared_lock lock(state->lock);
    auto& toc=*state->catalog;
    CheckIndexNames(toc);
    std::vector<unsigned> hits(toc.archives.size());
    bool strings=false,localization=false;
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
                ++hits[file.archive];
                if (path=="loc/"+language+"/strings_db.lua")
                    strings=toc.archives[file.archive]=="gamedata\\loc_"+language+".scd";
                if (path=="lua/system/localization.lua")
                    localization=toc.archives[file.archive]=="gamedata\\lua.scd";
                ++checked;
                continue;
            }
        }
        throw std::runtime_error("File index mismatch in "+toc.archives[file.archive]+" at "+path);
    }
    for (unsigned i=0;i<bound.size();++i)
        if (bound[i]) Need(hits[i]!=0,"No entries in toc.win.bdf for "+toc.archives[i]);
    Need(strings && localization,"Language database missing from toc.win.bdf. Verify the installed game language.");
    return checked;
}
} // namespace

StockGameData::StockGameData(const std::string& directory,const std::string& requested) {
    Need(!current && !DISK_GetFileSystem() && !DISK_HasCatalog(),"Game data must be mounted at startup");
    auto root=fs::canonical(directory);
    auto bin=root/"bin";
    auto init=StockFile(bin/"GameDataPath.lua");
    CheckIndexHeader(root/"toc.win.bdf");
    language=InstalledLanguage(root/"gamedata",requested);
    Startup paths(root,language);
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
        checked=CheckCatalog(paths.requested,language);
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
