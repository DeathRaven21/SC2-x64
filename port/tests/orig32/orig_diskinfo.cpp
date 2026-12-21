#include "disk.h"
#include "../disk_fixture.h"

namespace disk_info {
using namespace disk32;
using namespace disk_fixture;
struct Info { U flags,size; uint64_t fileTime; };
static bool Query(const char* path,Info* out,bool archives,bool platform) {
    return Call(0x4750b0,{},{P(path),P(out),U(archives),U(platform)})&255;
}
static void Invalidate(const char* path) { Call(0x4750f0,{},{P(path)}); }
static Mount MountFile(const char* name) { return Mount(name); }
static void Write(const char* path,const Bytes& data) {
    U stream=0;
    Call(0x475120,{},{P(&stream),P(path)});
    Expect(stream);
    Expect(Call(Slot(stream,7),{0,stream},{P(data.data()),U(data.size())})&255);
    Call(Slot(stream,0),{0,stream},{1});
}
} // namespace disk_info
#include "../diskinfo_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    disk32::Setup();
    SetImport(0x10c5514,reinterpret_cast<void*>(WriteFile));
    SetImport(0x10c554c,reinterpret_cast<void*>(GetFileAttributesExW));
    SetImport(0x10c5524,reinterpret_cast<void*>(DosDateTimeToFileTime));
    int status=disk_info::Run(argc>1?std::atoi(argv[1]):64);
    disk32::Finish();
    return status;
}
