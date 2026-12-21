#include "../src/moho/Disk.h"
#include "disk_fixture.h"

namespace disk_info {
using namespace disk_fixture;
using Info=Moho::DiskFileInfo;
static bool Query(const char* path,Info* out,bool archives,bool platform) {
    return Moho::DISK_GetInfo(path,out,archives,platform);
}
static void Invalidate(const char* path) { Moho::DISK_Invalidate(path); }
static auto MountFile(const char* name) { return Moho::DISK_Mount(name); }
static void Write(const char* path,const Bytes& data) {
    auto stream=Moho::DISK_OpenWrite(path);
    Expect(stream && stream->VirtWrite(data.data(),U(data.size())));
}
} // namespace disk_info
#include "diskinfo_script.inc"

int main(int argc,char** argv) {
    if (Moho::DISK_GetInfo("no_extension_for_diskinfo",nullptr,true,true)) return 1;
    return disk_info::Run(argc>1?std::atoi(argv[1]):64);
}
