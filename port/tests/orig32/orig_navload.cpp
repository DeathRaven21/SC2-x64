#include "navschedule_driver.h"
#include "../navload_fixture.h"

namespace navload {
struct Original : OriginalManager {
    Grid fallback;
    explicit Original(const Scene& d):OriginalManager(d),
        fallback(d.w,d.h,d.costs.data()) {}
    U First() {
        U slot=Call(0xb4de20,{P(&manager)});
        if (!Read(slot)) return 0;
        return Read(Read(Read(slot))+4);
    }
    bool Load(U i,bool waves) {
        // Provide the original default grid handle when a wave constructor
        // needs dimensions after the diagnostic reader clears the layers.
        nav32::Write(0x18f95e0,waves ? P(fallback.owner) : 0);
        U ok=i%2 ? Call(0xb4dd70,{P(&manager),P("input.paths")})
            : Call(0xb4d410,{},{manager,P(&manager),P("input.paths")});
        nav32::Write(0x18f95e0,0);
        return ok&255;
    }
    bool Active(U id) { return Call(0xb4f910,{0,0,0,0,manager+0x5c},{id})&255; }
    void Save() { Call(0xb4dd60,{P("output.paths"),P(&manager)}); }
};
} // namespace navload

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5368,reinterpret_cast<void*>(SetFilePointerEx));
    SetImport(0x10c5558,reinterpret_cast<void*>(CreateFileW));
    SetImport(0x10c5514,reinterpret_cast<void*>(WriteFile));
    SetImport(0x10c5550,reinterpret_cast<void*>(ReadFile));
    SetImport(0x10c55bc,reinterpret_cast<void*>(CloseHandle));
    navwave::Setup();
    HookJump(0xf21edc,reinterpret_cast<void*>(navschedule::Format));
    return navload::Run<navload::Original>(argc,argv);
}
