#include "vfs.h"
#include "../vfs_fixture.h"

namespace vfs_test {
using vfs32::Vfs;
using vfs32::Info;
static HANDLE WINAPI RegisterFont(void* p,DWORD size,void*,DWORD* count) {
    Register(p,size);
    *count=1;
    return reinterpret_cast<HANDLE>(1);
}
static void Fonts(Vfs&) {
    SetImport(0x10c5210,reinterpret_cast<void*>(RegisterFont));
    Call(0x433300);
}
static bool LoadToc(const char* root) {
    SetImport(0x10c5464,reinterpret_cast<void*>(QueryPerformanceCounter));
    SetImport(0x10c5468,reinterpret_cast<void*>(QueryPerformanceFrequency));
    Call(0x471dd0,{},{disk32::disk,P(root),1});
    return Call(0x474f90)!=0;
}
} // namespace vfs_test
#include "../vfs_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    vfs32::Prepare(vfs_test::Watch);
    int status=vfs_test::Run(argc,argv);
    disk32::Finish();
    return status;
}
