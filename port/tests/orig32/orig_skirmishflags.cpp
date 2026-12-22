#include "frontend_scene.h"
#include "blueprint.h"
#include "../skirmishflags_fixture.h"

namespace skirmishflags {
using stats32::Text;
static U wrapper;
static U __cdecl Lua() { return wrapper; }
static U __cdecl Read(const char* path,U* env) {
    if (!Reader(path)) return 0;
    U object[5]{};
    blueprint32::Get(wrapper,object,"palette");
    Call(0x426620,{0,P(env)},{P(object)});
    Call(0x422870,{0,P(object)});
    return 1;
}
struct Original {
    script32::State vm;
    Original() {
        frontend32::Prepare();
        stats32::PrepareValues(true);
        HookJump(0xac1100,reinterpret_cast<void*>(Lua));
        HookJump(0x503090,reinterpret_cast<void*>(Read));
        wrapper=P(vm.wrapper);
        Check(!vm.Run(script));
    }
    std::string Faction(int race) {
        Text result{};
        Check(Call(0xc7a390,{},{P(&result),U(race)})==P(&result));
        return stats32::Take(result);
    }
    std::string Flag(int race,int index) {
        Text result{};
        Check(Call(0xc799a0,{0,U(race)},{P(&result),U(index)})==P(&result));
        auto path=stats32::Take(result);
        Check(Call(0xc09d60,{0,U(race)},{P(&result),U(index)})==P(&result));
        Check(path==stats32::Take(result));
        Check(!vm.Top());
        return path;
    }
};
} // namespace skirmishflags
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return skirmishflags::Run<skirmishflags::Original>(argc,argv);
}
