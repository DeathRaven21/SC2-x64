#include "../src/moho/VirtualFileSystem.h"
#include "../src/moho/CommandLine.h"
#include "vfs_fixture.h"

namespace vfs_test {
using Info=Moho::DiskFileInfo;
using Paths=std::vector<std::pair<std::string,std::string>>;
struct Vfs {
    Moho::CVFSImpl* fs;
    static Moho::DiskMappings Convert(const Paths& paths) {
        Moho::DiskMappings out;
        for (auto& p:paths) out.push_back({p.first,p.second});
        return out;
    }
    Vfs(const Paths& paths,const char* base) {
        static const char* argv[]{"vfs","/EnableDiskWatch"};
        static Moho::CommandLine args(2,argv);
        auto system=Moho::DISK_CreateFileSystem(Convert(paths),base,{Moho::DISK_Find,&args,Watch});
        fs=static_cast<Moho::CVFSImpl*>(system.get());
        Moho::DISK_SetFileSystem(std::move(system));
    }
    ~Vfs() { Moho::DISK_SetFileSystem({}); }
    void Reset(const Paths& paths,const char* root) { fs->Reset(Convert(paths),root); }
    void Add(const char* path,const char* prefix,bool directory,const char* alias="") {
        fs->AddSearchPath(path,prefix,directory,alias);
    }
    void Describe() {
        for (auto& path:fs->Paths())
            std::printf("M[%s|%s|%u]",path.physical.c_str(),path.prefix.c_str(),unsigned(bool(path.archive)));
    }
    auto Resolve(const char* path,Info* info) { return fs->Resolve(path,info); }
    auto Virtual(const char* path) { return fs->ToVirtual(path); }
    bool GetInfo(const char* path,Info* info) { return fs->GetInfo(path,info); }
    auto List(const char* root,const char* mask,bool recurse) {
        return mask ? fs->List(root,mask,recurse) : fs->ListDirectories(root);
    }
    auto Read(const char* path) { return Moho::DISK_ReadFile(path); }
};
static bool LoadToc(const char* root) { return Moho::DISK_LoadCatalog(root); }
static void Fonts(Vfs& vfs) {
    Moho::FontDecodeMaterial material;
    Expect(std::fread(material.data(),1,material.size(),stdin)==material.size());
    Moho::LoadGraphicsFonts(*vfs.fs,material,Register);
}
} // namespace vfs_test
#include "vfs_script.inc"

int main(int argc,char** argv) {
    return vfs_test::Run(argc,argv);
}
