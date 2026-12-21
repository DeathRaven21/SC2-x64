#include "fresh_script.h"
#include "../entitytransform_fixture.h"

namespace entitytransform {
static void Play(U sim,const Trial& d) {
    U entity[5]{};
    Call(0x500cb0,{0,0,0,0,attached},{0x1577d0c,P(entity)});
    blueprint32::Set(State(attached),entity,"entity_methods");
    blueprint32::Release(entity);
    U rules=Word(sim+0x8cc),army=Word(Word(sim+0x938));
    auto create=[&](U ordinal,float x,float z) {
        spawn32::Creation data{};
        data.army=army;data.bp=Call(0x5b6f60,{0,rules},{ordinal});
        data.pose[0]=1;data.pose[4]=x;data.pose[5]=d.spawnHeight;data.pose[6]=z;
        data.flag24=1;data.flag25=1;data.mode=d.layer;data.flag30=1;
        auto unit=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
        Verify(unit);
        return unit;
    };
    auto actor=create(d.Tank(),d.x,d.z);
    create(!d.Tank(),d.otherX,d.otherZ);
    U e=actor+8,mesh=0;
    U id=Call(0x75f360,{e,P(&mesh)},{U(-1),0x3f800000,0,0});
    Run("ornament="+std::to_string(id)+"\n"+d.probe);
    using armycreate::Show;
    U L=State(attached);
    for (auto* key:{"first","second","same"}) {
        Call(0x46f8c0,{},{L,P(key)});
        Show(Word(Word(L+0x20)-4));
        Call(0x426690,{},{L,1});
    }
    for (U j=0;j<7;++j) Show(Word(Word(e+0xfc)+4+4*j));
    Verify(Call(0x75f440,{id,e})&255);
    auto trace=[&] {
        Show(Word(e+0xd4));
        for (auto off:{0x98,0xb4,0x1ac})
            for (U j=0;j<7;++j) Show(Word(e+off+4*j));
        auto nav=Word(actor+0x768);
        Show(bool(nav));
        if (nav) for (auto off:{0x58,0x5c,0x38}) Show(Word(nav+off));
    };
    trace();
    Run(d.advance);
    trace();
}
} // namespace entitytransform
int main(int argc,char** argv) {
    return freshscript::Cases<entitytransform::Trial>(argc,argv,
        {0x7764b0,0x7766d0,0x777710,0x77a6b0,0x77acb0},entitytransform::Play);
}
