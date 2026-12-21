#include "vfs.h"
#include "script_state.h"
#include "../terraintypes_fixture.h"

namespace terrainlua {
using namespace disk32;
struct VM {
    script32::State state;
    vfs32::Vfs files{{},"."};
    U map[0x1578/4]{};

    explicit VM(const char* dir) {
        files.Add(dir,"/lua/common",true);
        Expect(Call(0x626fb0,{0,0,0,0,16},{P(map),16})==P(map));
        for (U i=0;i<256;++i) Call(0x6277d0,{0,P(map),i%16,0,i/16},{i});
    }
    ~VM() { Call(0x627110,{},{P(map)}); }
    void Read() {
        Call(0x627840,{0,P(state.wrapper)},{P(map)});
    }
    U Size() const { return (map[7]-map[6])/20; }
    U Token(U index) {
        U obj=map[6]+index*20;
        if (!Word(obj+4)) return 0;
        Expect(Word(obj+4)==5);
        U value[5]{};
        Call(0x46f3a0,{0,obj},{P(value),P("Token")});
        U result=Call(0xecc260,{0,P(value)});
        Call(0x41f710,{0,P(value)});
        return result;
    }
    U Blocked(U i) { return Call(0x627800,{0,P(map),i%16,0,i/16})&255u; }
    void CheckStack() { Expect(state.Top()==0); }
};
} // namespace terrainlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    int result=terrainlua::Run<terrainlua::VM>(argc>1 ? std::atoi(argv[1]) : 128);
    disk32::Finish();
    return result;
}
