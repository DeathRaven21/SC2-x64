#include "../src/moho/DiskInternals.h"
#include <cstdio>
#include <cstdlib>
#include <thread>

namespace disk_read {
using namespace Moho;
using U = uint32_t;
struct Stream {
    std::unique_ptr<gpg::Stream> object;
    unsigned Read(char* out, unsigned size) { return object->VirtRead(out,size); }
};
static auto MountFile(const char* name, const char* alias = nullptr) { return DISK_Mount(name,alias); }
static auto Copy(const char* name) { return DISK_CopyFile(name); }
static auto Read(const char* name) { return DISK_ReadFile(name); }
static Stream Open(const char* name) { return {DISK_Open(name)}; }
static std::string Encode(U index) { return disk::EncodeIndex(index); }
static U Decode(const char* name) { return disk::DecodeIndex(name); }
static void SetError(int code) { DISK_SetError(code); }
static std::string LastError() { return DISK_LastError(); }
static std::string Normalize(const char* path) { return DISK_Normalize(path); }
static void Preload(const char* name) { DISK_Preload(name); }
static void Evict(const char* name) { DISK_Evict(name); }
static void Clear() { DISK_ClearPreloads(); }
struct Resolver : CVirtualFileSystem {
    void Reset(const DiskMappings&, const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
    std::string Resolve(const char* name, DiskFileInfo* flag) override {
        if (flag) std::abort();
        std::printf("R");
        return Normalize(name);
    }
    std::vector<std::string> List(const char*, const char*, bool) override { std::abort(); }
};
static void Begin() {
    DISK_SetFileSystem(std::make_unique<Resolver>());
    if (!DISK_GetFileSystem()) std::abort();
}
static void End() { DISK_SetFileSystem({}); }
} // namespace disk_read
#include "diskread_script.inc"

int main(int argc, char** argv) {
    if (disk_read::Decode("#1") != ~0u) return 1;
    if (argc>1 && !std::strcmp(argv[1],"--archives")) return disk_read::Run(argc,argv);
    Moho::DISK_SetError(2);
    auto before = Moho::DISK_LastError();
    std::thread worker([&] {
        if (!Moho::DISK_LastError().empty()) std::abort();
        Moho::DISK_SetError(13);
        if (Moho::DISK_LastError() == before) std::abort();
    });
    worker.join();
    if (Moho::DISK_LastError()!=before) return 1;
    return disk_read::Run(argc,argv);
}
