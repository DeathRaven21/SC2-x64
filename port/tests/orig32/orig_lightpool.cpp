#include "bvser.h"
#include "../lightpool_fixture.h"

namespace lightpool {
static U __stdcall ThreadId() { return 42; }
struct Pool {
    static constexpr U controller=0x18ed408,pool=controller+4;
    Pool() { Call(0x9d3d90); }
    ~Pool() { Call(0x9d3e00); }
    U Allocate() { return Call(0x9d3f40,{0,controller}); }
    bool Active(U id) { return (Call(0x9d5540,{0,0,0,0,pool},{id})&255)!=0; }
    void Release(U id) { Call(0x9d54d0,{0,id,0,0,pool}); }
    void Clear() { Call(0x9d3ea0); }
};
} // namespace lightpool

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(lightpool::ThreadId));
    return lightpool::Run<lightpool::Pool>(argc>1?std::atoi(argv[1]):256);
}
