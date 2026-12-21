#include "../src/moho/DiskInternals.h"
#include "../src/moho/DiskBdf.h"

namespace disk_catalog {
using namespace Moho;
using Info = DiskFileInfo;
using U = uint32_t;
static bool HasCatalog() { return DISK_HasCatalog(); }
static bool Load(const char* name,bool setRoot) { return DISK_LoadCatalog(name,setRoot); }
static U LoadBdf(const char* path,bool physical) {
    BasicBDFLoadInterface basic;
    PhysicalAllocEntry1BDFLoadInterface alternate;
    gpg::Bdf bdf(physical ? alternate : basic);
    return DISK_LoadBdf(bdf,path);
}
static U TestRead(const char* path,U length) {
    BasicBDFLoadInterface io;
    auto input=DISK_Open(path);
    U out=U(input->GetByte());
    std::vector<char> bytes(length+1);
    for (U n:{0u,1u,length}) out=(out<<1)|U(io.Read(input.get(),bytes.data(),n));
    return out;
}
static auto Root() { return disk::Get()->root; }
static auto Resolve(const char* path) { return DISK_ResolveCatalog(path); }
static auto Name(const char* path) { return DISK_CatalogName(path); }
static bool Stat(const char* path, Info* out) { return DISK_CatalogInfo(path,out); }
static auto Read(const char* path) { return DISK_ReadFile(path); }
static auto Copy(const char* path) { return DISK_CopyFile(path); }
struct Stream {
    std::unique_ptr<gpg::Stream> input;
    unsigned Read(char* data,unsigned count) { return input->VirtRead(data,count); }
};
static Stream Open(const char* path) { return {DISK_Open(path)}; }
static auto MountFile(const char* path,const char* alias=nullptr) { return DISK_Mount(path,alias); }
static void List(const char* path,const char* pattern,bool recurse,std::vector<std::string>& out) {
    DISK_ListCatalog(path,pattern,recurse,out);
}
} // namespace disk_catalog
#include "diskcatalog_script.inc"

int main(int argc,char** argv) {
    return disk_catalog::Run(argc,argv);
}
