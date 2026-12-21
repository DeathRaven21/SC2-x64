#pragma once
#include "script_state.h"
#include "bvser.h"
#include <string>
namespace korelua {
using namespace bvser32;
struct VM {
    script32::State state;
    U L=state.Get();
    VM() {
        if (Call(0xee8360,{},{L}) || state.Top()) std::abort();
        // This isolated original image does not have the game's per-frame
        // GC scheduling. Keep the explicit full collections performed by
        // serialize.tostring and suspend automatic steps during this test.
        Run("collectgarbage('stop')");
    }
    void Run(const std::string& text) {
        if (!state.Run(text.c_str()) && !state.Top()) return;
        auto* error=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        std::fprintf(stderr,"LuaPlus: %s\n",error ? error : "(stack)");
        std::abort();
    }
    std::string Result(unsigned i) {
        Call(0x46f8c0,{},{L,P("probe")});
        auto id=std::to_string(i);
        Call(0xecf8b0,{},{L,P(id.data()),U(id.size())});
        if (Call(0xececf0,{},{L,1,1,0}) || state.Top()!=1) {
            auto* err=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
            std::fprintf(stderr,"LuaPlus test %u: %s\n",i,err?err:"(stack)");
            std::abort();
        }
        auto* text=reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)}));
        std::string value(text);
        Call(0x426690,{},{L,1});
        return value;
    }
};
} // namespace korelua
static void RegisterArchive() {
    bvser32::Redirect();
    for (uint32_t fn:{0x10657f0,0x1065810,0x1065850,0x1065870,0x10658a0,0x10658e0,
                      0x1065920,0x1065940,0x1065970,0x10659b0,0x10659f0,0x1065a10,0x1065a40,
                      0x1065a80,0x1065ac0,0x1065ae0,0x1065b10,0x1065b50,0x1065b90,0x1065bb0,
                      0x1065be0,0x1065c20,0x1065c60,0x1065c80,0x1065cb0,0x1065cf0}) Call(fn);
    Call(0xb661b0);
}
