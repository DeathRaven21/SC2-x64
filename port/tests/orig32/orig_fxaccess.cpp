#include "bvser.h"
#include "engine_stats.h"
#include "../fxaccess_fixture.h"

namespace fxaccess {
using bvser32::Word;
using bvser32::Slot;
struct Original {
    U shell[0x40/4]{0x136dcd4},data[0x150/4]{},table[21]{},hold[0x150/4]{};
    U base=P(shell),item=P(data),textures[3]{},empty=0;
    float params[12]{};
    static void __thiscall Change(U,U slot,U count) { Changed(slot,count); }
    Original() {
        bvser32::Redirect();
        std::memcpy(table,reinterpret_cast<void*>(0x136de04),sizeof table);
        table[18]=P(reinterpret_cast<void*>(Change));
        data[0]=P(table);
        Word(item+0x48)=P(params);
        Word(item+0xc0)=P(textures);
        empty=Call(Slot(item,5),{0,item},{0});
        Check(empty==0x18f8e84 && !Word(empty+20));
    }
    ~Original() { Call(0x10aba40); }
    void Defaults(const Case& c) {
        Call(Slot(base,4),{0,base},{c.n,P(c.name)});
        Call(Slot(base,12),{0,base},{c.n,floats::Bits(c.f[0])});
        Call(Slot(base,11),{0,base},{c.n,P(&c.v)});
        Call(Slot(base,13),{0,base},{c.n,P(c.f),4});
        Call(Slot(base,14),{0,base},{c.n,0});
        Call(Slot(base,15),{0,base},{0});
        Call(Slot(base,16),{0,base},{0,~0u});
        Call(Slot(base,17),{0,base});
        U ref=~0u;
        Check(!Call(Slot(base,5),{0,base},{c.n}) && !Call(Slot(base,10),{0,base},{c.n}));
        Check(Call(Slot(base,6),{0,base},{P(&ref),c.n})==P(&ref) && !ref);
        floats::Print(float(CallF(Slot(base,7),{0,base},{c.n})));
        U v[3]{1,2,3},q[4]{1,2,3,4};
        Check(Call(Slot(base,8),{0,base},{P(v),c.n})==P(v));
        Check(Call(Slot(base,9),{0,base},{P(q),c.n})==P(q));
        floats::Print(v);
        floats::Print(q);
        Call(Slot(item,14),{0,item},{c.n,0});
        Check(!Call(Slot(item,10),{0,item},{c.n}));
        Call(Slot(item,17),{0,item});
        Call(0x735ec0,{0,item},{c.n,3});
        Call(Slot(item,19),{0,item},{c.n});
        Call(Slot(item,20),{0,item});
    }
    void Parameters(const Case& c) {
        Call(Slot(item,12),{0,item},{c.slot,floats::Bits(c.f[0])});
        floats::Print(params[c.slot]);
        floats::Print(float(CallF(Slot(item,7),{0,item},{c.slot})));
        Call(Slot(item,13),{0,item},{c.slot,P(c.f),4});
        U v[3]{},q[4]{};
        Call(Slot(item,8),{0,item},{P(v),c.slot});
        Call(Slot(item,9),{0,item},{P(q),c.slot});
        floats::Print(v);
        floats::Print(q);
        Call(Slot(item,11),{0,item},{c.slot,P(&c.v)});
        for (float x:params) floats::Print(x);
    }
    void Texture(const Case& c) {
        Call(Slot(item,4),{0,item},{c.texture,P(c.name)});
        U owner=~0u;
        Check(Call(Slot(item,6),{0,item},{P(&owner),c.texture})==P(&owner));
        U name=Call(Slot(item,5),{0,item},{c.texture});
        Check(owner ? name==owner+8 && Word(owner+4)==2 : name==empty);
        std::printf("[%s]",reinterpret_cast<stats32::Text*>(name)->c_str());
        Call(Slot(item,4),{0,item},{c.texture,c.n&1 ? 0:P("")});
        Check(Call(Slot(item,5),{0,item},{c.texture})==empty && !textures[c.texture]);
        if (owner) {
            Check(Word(owner+4)==1);
            std::printf("[%s]",reinterpret_cast<stats32::Text*>(owner+8)->c_str());
            Word(P(hold)+0xc0)=P(&owner);
            Call(0x735ef0,{0,P(hold)},{0,0});
            Check(!owner);
        }
    }
};
} // namespace fxaccess
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return fxaccess::Run<fxaccess::Original>(argc,argv);
}
