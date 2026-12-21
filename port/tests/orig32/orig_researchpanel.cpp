#include "research_panel.h"

static void __cdecl Refresh() {}
static void __stdcall RefreshItem(unsigned) {}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    army32::RegisterConstants();
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    for (auto ctor:{0x108e0e0,0x108e0f0,0x108e100,0x108e110,0x108e120,0x108e130,0x108e140})
        Call(ctor);
    // The PC window is not present in the offline test. Observe the original
    // balance changes, Lua queries and queued research with paint calls omitted.
    for (auto addr:{0xbfe960,0xbfde40,0xbfd9c0}) HookJump(addr,reinterpret_cast<void*>(Refresh));
    for (auto addr:{0xbfe220,0xbfea90}) HookJump(addr,reinterpret_cast<void*>(RefreshItem));
    int result=researchpanel::Run<researchpanel::Original>(argc,argv);
    army32::ReleaseConstants();
    return result;
}
