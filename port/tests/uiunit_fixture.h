#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace uiunit {
using U=std::uint32_t;
struct Command { U init,exit; const char* name; };
constexpr Command commands[]={
    {0x108a950,0x10bc400,"SetFocusArmy"},
    {0x108aa50,0x10bc4c0,"RenameUnit"},
    {0x108aa90,0x10bc4f0,"UI_ShowRenameDialog"}
};
constexpr char setup[]=R"(
result=''
function LOC(s) return 'session '..s end
function import(path)
    result=result..'['..path..']'
    return {ShowRenameDialog=function(...)
        result=result..select('#',...)..':'..tostring((...))
    end}
end
)";
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Message(const char* s) { std::printf(" {%s}",s); }
inline void Packet(const char* bytes,U n) {
    std::printf(" /");
    for (U i=0;i<n;++i) std::printf("%02x",unsigned(static_cast<unsigned char>(bytes[i])));
}
struct Plan {
    U i;
    bool Active() const { return i%11!=3; }
    bool Debug() const { return i%7>2; }
    U State() const { return i%7<4?3:i%4; }
    U Count() const { return i%9<6?1:i%9-6; }
    bool Other() const { return i%13==4; }
    const char* Name() const {
        const char* names[]={"","Pilot","A long existing custom unit name"," Scout #17 "};
        return names[i%4];
    }
};
template<class Host> int Run(int count) {
    for (U i=0;i<unsigned(count);++i) {
        std::printf("%u",i);
        Plan p{i};
        Host h(p);
        for (const auto* cmd:{"SetFocusArmy","SetFocusArmy 1 2","SetFocusArmy 1",
                              "setfocusarmy 0abc","SetFocusArmy -1","SetFocusArmy nope"}) {
            h.Execute(cmd);
            std::printf(" @%d",h.Focus());
        }
        h.Execute("RenameUnit");
        h.Execute("UI_ShowRenameDialog any");
        h.Execute("renameunit \"   Star  Pilot    \"");
        h.Execute("RenameUnit To the moon");
        h.Execute("RenameUnit \"  \"");
        char input[92];
        std::snprintf(input,sizeof input,"RenameUnit A long custom name for unit %u",i);
        h.Execute(input);
        h.Execute("UI_ShowRenameDialog");
        h.End();
        std::puts("");
    }
    return 0;
}
} // namespace uiunit
