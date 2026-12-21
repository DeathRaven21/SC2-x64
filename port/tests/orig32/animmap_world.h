#pragma once
#include "bvser.h"
#include "../animmap_fixture.h"

namespace animmap {
using bvser32::Word;
struct Rules {
    U* vt;
    U f[43]{},pack[29]{},entry[9]{};
    static std::string Key(U id) {
        U size=Word(id+20);
        return std::string(reinterpret_cast<char*>(Word(id+24)<16?id+4:Word(id+4)),size);
    }
    static U __thiscall FindPack(Rules* self,U id) {
        auto key=Key(id);TraceKey('P',key);return IsPack(key)?P(self->pack):0;
    }
    static U __thiscall FindRaw(Rules*,U id) {
        auto key=Key(id);TraceKey('R',key);return Raw(key);
    }
    Rules():vt(f) {
        f[41]=P(reinterpret_cast<void*>(FindRaw));f[42]=P(reinterpret_cast<void*>(FindPack));
        pack[25]=P(entry);pack[26]=P(entry+9);entry[8]=3;
    }
};
struct Original {
    Rules rules;
    U data[4]{},m=P(data);
    explicit Original(U i) {
        Check(Call(0x71c610,{0,0,0,0,m},{i})==m && data[3]==i);
    }
    ~Original() { Call(0x71c640,{m});Check(!data[1] && !data[2]); }
    void Declare(const char* k) { Call(0x71c670,{},{m,P(&k)}); }
    void Clear(const char* k,U l) { Call(0x71c870,{m,0,0,0,0,P(&k)},{l}); }
    void All(U l) { Call(0x71c820,{0,l},{m}); }
    void Bind(const char* k,const char* v,U l) { Call(0x71c6e0,{0,m,P(&k)},{P(&v),l,P(&rules)}); }
    void Trace(const char* key) {
        U p=Call(0x71c8f0,{0,0,0,0,m,P(&key)});
        Check(p==Call(0x71c910,{0,0,0,0,m,P(&key)}));
        U a=Call(0x71c8c0,{0,0,0,0,m,P(&key)});
        std::printf("%u%u%u%u ",data[2],p?Word(p):9,p?Word(p+12):9,a);
    }
};
} // namespace animmap
