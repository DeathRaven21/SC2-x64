#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace meshselect {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char* commands[]{"dbg_SetTextureSetByName","dbg_SetMeshVisible"};
constexpr const char* names[]{"Default","RED","blue army","red","aLongMaterialSetName"};
struct Plan {
    U i;
    bool Session() const { return i%19!=0; }
    bool Select(U j) const { return (i>>j)&1; }
    bool Expired() const { return i%3==0; }
    U Id(U j) const { return 40+j; }
    bool Show(U j) const { return (i>>(j+4))&1; }
    bool Model(U j) const { return (i+j)%7!=0; }
    U Sets() const { return (i/2)%6; }
    U Lods() const { return (i/3)%3; }
};
inline void Log(const char* s) { std::printf(" {%s}",s); }
inline void State(U index,bool visible,bool dirty) { std::printf("/%u:%d%d",index,int(visible),int(dirty)); }
template<class Host> int Run(int count) {
    for (U i=0;i<U(count);++i) {
        std::printf("%u",i);
        Host h(Plan{i});
        for (auto* s:{"dbg_SetMeshVisible","dbg_SetMeshVisible 1","dbg_SetMeshVisible true extra",
                     "dbg_SetTextureSetByName reD ignored","dbg_SetTextureSetByName",
                     "dbg_SetTextureSetByName reD","dbg_SetMeshVisible fAlSe",
                     "dbg_SetTextureSetByName \"BLUE army\"","dbg_SetMeshVisible TRUE",
                     "dbg_SetTextureSetByName aLongMaterialSetName","dbg_SetMeshVisible yes",
                     "dbg_SetTextureSetByName missing","dbg_SetMeshVisible false",
                     "dbg_SetTextureSetByName DEFAULT","dbg_SetMeshVisible true"})
            h.Execute(s);
        std::puts("");
    }
    return 0;
}
} // namespace meshselect
