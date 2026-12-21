#include "VirtualFileSystem.h"
#include "CommandLine.h"
#include "DiskInternals.h"
#include "Path.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cstring>

namespace Moho {
namespace {
using disk::Path;
using Names = std::vector<std::string>;

bool Starts(const std::string& s, const std::string& prefix) {
    return s.compare(0,prefix.size(),prefix)==0;
}
std::string Root(const char* name) {
    auto result = gpg::STR_ToLower(name);
    if (result.empty() || result.back()!='/') result += '/';
    return result;
}
std::string Slashes(std::string s) {                                           // 0x483820
    std::replace(s.begin(),s.end(),'\\','/');
    return s;
}
void Finish(Names& result) {                                                   // 0x486670, 0x4867b0
    std::sort(result.begin(),result.end());
    result.erase(std::unique(result.begin(),result.end()),result.end());
}

void ArchiveFiles(const DiskSearchPath& entry, const std::string& prefix,
                  const std::string& mask, bool recurse, Names& result) {       // 0x484340
    const auto& zip = entry.archive->archive;
    for (unsigned i=0; i<zip.Count(); ++i) {
        auto file = Slashes(gpg::STR_ToLower(zip.Header(i).name.c_str()));
        if (!Starts(file,prefix)) continue;
        auto tail = file.c_str()+prefix.size();
        auto last = std::strrchr(tail,'/');
        if (last && !recurse) continue;
        if (gpg::STR_WildMatch(last ? last+1 : tail,mask.c_str())==1)
            result.push_back(entry.prefix+file);
    }
}

void ArchiveDirectories(const DiskSearchPath& entry, const std::string& prefix,
                        Names& result) {                                      // 0x484c10
    const auto& zip = entry.archive->archive;
    for (unsigned i=0; i<zip.Count(); ++i) {
        auto file = Slashes(gpg::STR_ToLower(zip.Header(i).name.c_str()));
        if (!Starts(file,prefix)) continue;
        auto end = file.find('/',prefix.size());
        if (end==std::string::npos) continue;
        auto path = entry.prefix+file.substr(0,end);
        if (result.empty() || result.back()!=path) result.push_back(std::move(path));
    }
}
} // namespace

std::unique_ptr<CVirtualFileSystem> DISK_CreateFileSystem(const DiskMappings& mappings,
                                                         const char* base, DiskSearchServices host) {
    return std::make_unique<CVFSImpl>(mappings,base,host);
}

CVFSImpl::CVFSImpl(const DiskMappings& mappings, const char* base, DiskSearchServices host)
    : mHost(host) { Reset(mappings,base); }                                    // 0x482930

void CVFSImpl::Reset(const DiskMappings& mappings, const char* base) {           // 0x482a10
    mPaths.clear();
    Path root(base);
    for (auto& mapping:mappings) Expand(mapping,root);
}

void CVFSImpl::Expand(const DiskMapping& mapping, const Path& base) {            // 0x482b40
    auto spec = Complete(Path(mapping.path.c_str()),base).Normalized();
    auto parent = spec.Parent();
    struct Match { Path path; bool directory; };
    std::vector<Match> matches;
    for (auto& entry:mHost.find(spec.Windows().c_str())) {
        auto path = parent;
        path.Append(entry.name.c_str());
        matches.push_back({std::move(path),entry.directory});
    }
    // Preserve the old Boost path component ordering within each wildcard.
    std::sort(matches.begin(),matches.end(),[](const Match& a,const Match& b) { // 0x486580, 0x4884c0
        auto lhs = a.path.Parts(), rhs = b.path.Parts();
        return lhs==rhs ? a.directory<b.directory : lhs<rhs;
    });
    for (auto& match:matches) Add(match.path,mapping.prefix,match.directory,{});
}

void CVFSImpl::AddSearchPath(const char* path, const std::string& prefix,         // 0x482a80
                             bool directory, const char* alias) {
    Add(Path(path),prefix,directory,Path(alias ? alias : ""));
}

void CVFSImpl::Add(const Path& path, const std::string& prefix, bool directory,
                   const Path& alias) {                                        // 0x482f90
    DiskSearchPath entry;
    entry.physical = gpg::STR_ToLower(path.Windows().c_str());
    entry.prefix = Root(prefix.c_str());
    gpg::LOG_Printf("DISK: AddSearchPath: '%s', mounted as '%s'",
                    entry.physical.c_str(),entry.prefix.c_str());
    if (directory) {
        if (mHost.commandLine && mHost.commandLine->Find("/EnableDiskWatch") && mHost.addWatch)
            mHost.addWatch(entry.physical.c_str());
    } else {
        entry.archive = DISK_Mount(entry.physical.c_str(),alias.Windows().c_str());
        if (!entry.archive) return;
    }
    mPaths.push_back(std::move(entry));
}

std::string CVFSImpl::ResolvePath(const std::string& name, DiskFileInfo* info) { // 0x483630
    for (auto& entry:mPaths) {
        if (!Starts(name,entry.prefix)) continue;
        auto local = entry.physical + name.substr(entry.prefix.size()-1);
        std::replace(local.begin()+entry.physical.size(),local.end(),'/','\\');
        if (DISK_GetInfo(local.c_str(),info,bool(entry.archive),false)) return local;
    }
    return {};
}

std::string CVFSImpl::Resolve(const char* path, DiskFileInfo* info) {            // 0x483360
    auto name = gpg::STR_ToLower(path);
    if (DISK_HasCatalog()) {
        auto resolved = DISK_ResolveCatalog(name.c_str());
        if (!resolved.empty()) return resolved;
    }
    auto resolved = ResolvePath(name,info);
    if (resolved.empty()) {
        if (auto ext = PATH_Extension(name.c_str())) {
            auto alternate = PATH_ChangeExtension(name.c_str(),(std::string("win.")+ext).c_str());
            resolved = ResolvePath(alternate,info);
        }
    }
    return resolved;
}

std::string CVFSImpl::ToVirtual(const char* path) {                              // 0x483860
    auto name = gpg::STR_ToLower(path);
    if (gpg::STR_EndsWith(name.c_str(),".bp")) {
        auto data = name.find("\\data\\");
        if (data!=std::string::npos) return Slashes(name.substr(data+5));
    }
    if (DISK_HasCatalog()) {
        auto result = DISK_CatalogName(name.c_str());
        if (!result.empty()) return result;
    }
    for (auto& entry:mPaths) {
        auto end = entry.physical.size();
        if (!Starts(name,entry.physical) || name.size()<=end || name[end]!='\\') continue;
        auto result = entry.prefix + Slashes(name.substr(end+1));
        if (auto ext = PATH_Extension(result.c_str())) {
            auto stem = PATH_ChangeExtension(result.c_str(),nullptr);
            auto platform = PATH_Extension(stem.c_str());
            if (platform && !_stricmp(platform,"win")) return PATH_ChangeExtension(stem.c_str(),ext);
        }
        return result;
    }
    return {};
}

bool CVFSImpl::GetInfo(const char* path, DiskFileInfo* info) {                    // 0x483d70
    auto name = gpg::STR_ToLower(path);
    if (DISK_HasCatalog() && DISK_CatalogInfo(name.c_str(),info)) return true;
    for (auto& entry:mPaths) {
        if (!Starts(name,entry.prefix)) continue;
        // This slot attempts the platform suffix at each search path.
        // Resolve() instead tries all literal names before a second pass.
        auto local = entry.physical + name.substr(entry.prefix.size()-1);
        if (DISK_GetInfo(local.c_str(),info,bool(entry.archive),true)) return true;
    }
    return false;
}

Names CVFSImpl::List(const char* name, const char* pattern, bool recurse) {       // 0x483fc0
    Names result;
    auto root = Root(name);
    auto mask = gpg::STR_ToLower(pattern);
    for (auto& entry:mPaths) {
        if (!Starts(root,entry.prefix) && !(recurse && Starts(entry.prefix,root))) continue;
        auto offset = std::min(root.size(),entry.prefix.size());
        auto tail = root.substr(offset);
        if (entry.archive) ArchiveFiles(entry,tail,mask,recurse,result);
        else DirectoryFiles(entry.physical+root.substr(offset-1),entry.prefix+tail,mask,recurse,result);
    }
    Finish(result);
    return result;
}

void CVFSImpl::DirectoryFiles(const std::string& local, const std::string& prefix,
                              const std::string& mask, bool recurse, Names& result) { // 0x484570
    for (auto& file:mHost.find((local+"*.*").c_str())) {
        auto name = gpg::STR_ToLower(file.name.c_str());
        if (file.directory) {
            if (recurse && name!="." && name!="..")
                DirectoryFiles(local+file.name+"/",prefix+name+"/",mask,true,result);
        } else if (gpg::STR_WildMatch(name.c_str(),mask.c_str())==1) {
            result.push_back(prefix+name);
        }
    }
}

Names CVFSImpl::ListDirectories(const char* name) {                             // 0x484980
    Names result;
    auto root = Root(name);
    for (auto& entry:mPaths) {
        if (!Starts(root,entry.prefix)) continue;
        auto offset = entry.prefix.size();
        auto tail = root.substr(offset);
        if (entry.archive) ArchiveDirectories(entry,tail,result);
        else {
            auto local = entry.physical + root.substr(offset-1);
            for (auto& file:mHost.find((local+"\\*.*").c_str()))               // 0x484e80
                if (file.directory && file.name!="." && file.name!="..")
                    result.push_back(entry.prefix+tail+gpg::STR_ToLower(file.name.c_str()));
        }
    }
    Finish(result);
    return result;
}
} // namespace Moho
