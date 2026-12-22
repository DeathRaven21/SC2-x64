#include "script_state.h"
#include "bvser.h"
#include <string>
namespace luapairs {
using namespace bvser32;
struct VM {
    script32::State state;
    U L=state.Get();
    U root[2]{P(state.wrapper),Lookup(0x1530854)};
    void Run(const std::string& code) {
        if (!state.Run(code.c_str()) && !state.Top()) return;
        auto* message=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        std::fprintf(stderr,"LuaPlus object: %s\n",message?message:"top");
        std::abort();
    }
    void Table(U* result) {
        U globals[5]{};
        Call(0xed2c40,{0,P(state.wrapper)},{P(globals)});
        Call(0x46f3a0,{0,P(globals)},{P(result),P("world")});
        Call(0x422870,{0,P(globals)});
    }
    U Count() {
        U table[5]{};
        Table(table);
        U count=Call(0xecd6c0,{0,P(table)});
        Call(0x422870,{0,P(table)});
        if (state.Top()) std::abort();
        return count;
    }
    void Save(FILE* file) {
        Writer a(file);
        Call(0xb67050,{P(root),0,0,0,0,P(&a)});
        U table[5]{};
        Table(table);
        Call(0x877140,{0,0,0,0,0,P(&a)},{P(table)});
        Call(0x422870,{0,P(table)});
        if (state.Top()) std::abort();
    }
    void Load(FILE* file) {
        Reader a(file);
        Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(root)});
        U table[5]{};
        Table(table);
        // The routine consumes its by-value LuaObject and unlinks it.
        Call(0x877380,{},{P(&a),table[0],table[1],table[2],table[3],table[4]});
        if (state.Top()) std::abort();
    }
};
} // namespace luapairs
#include "../luapairs_fixture.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    for (uint32_t fn:{0x10985e0,0x10657f0,0x1065810,0x1065850,0x1065870,0x10658a0,0x10658e0,
                      0x1065920,0x1065940,0x1065970,0x10659b0,0x1065c60,0x1065e00,0x1065e20,
                      0x1065e60,0x1065e90,0x1065ed0}) Call(fn);
    Call(0xb661b0);
    return luapairs::Run(argc,argv,"luapairs32.tmp");
}
