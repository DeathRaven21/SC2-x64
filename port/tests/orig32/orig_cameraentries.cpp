#include "vector_length.h"
#include "../cameraentries_fixture.h"

namespace cameraentries {
struct Original {
    U list[4]{};
    U Size() const { return (list[2]-list[1])/4; }
    U Capacity() const { return (list[3]-list[1])/4; }
    U Get(U pos) const { return reinterpret_cast<U*>(list[1])[pos]; }
    void Insert(U pos,U alias,U value) {
        U source=alias<Size() ? list[1]+4*alias : P(&value);
        Call(0x9c7b00,{source},{P(list),list[1]+4*pos});
    }
    ~Original() { if (list[1]) Call(0xbbc8a0,{},{list[1]}); }
    static void Limits() {
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0x9c7cc0);
        Check(vector32::captured);
    }
};
} // namespace cameraentries
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cameraentries::Cases<cameraentries::Original>(argc,argv);
}