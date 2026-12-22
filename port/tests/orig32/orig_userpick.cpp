#include "user_pick.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    bvser32::Redirect();
    Call(0x10671e0);
    Call(0x10647a0);
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    int rc=picktest::Run<picktest::Original>(argc,argv);
    FreeLibrary(dll);
    return rc;
}
