#include "fresh_model.h"
#include "../entitymeshlua_fixture.h"

namespace entitymeshlua {
static void Play(U sim,const Trial& d) {
    U entity[5]{};
    Call(0x500cb0,{0,0,0,0,attached},{0x1577d0c,P(entity)});
    U L=State(attached);
    blueprint32::Set(L,entity,"entity_methods");
    blueprint32::Release(entity);
    U rules=Word(sim+0x8cc),army=Word(Word(sim+0x938));
    spawn32::Creation data{};
    data.army=army;data.bp=Call(0x5b6f60,{0,rules},{0});
    data.pose[0]=1;data.pose[4]=d.x;data.pose[5]=d.spawnHeight;data.pose[6]=d.z;
    data.flag24=1;data.flag25=1;data.mode=d.layer;data.flag30=1;
    auto unit=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
    Verify(unit);
    auto e=unit+8;
    freshscript::Model model(unit,d.name);
    blueprint32::Spec spec;
    blueprint32::Blueprint mesh{};
    mesh.spec=&spec;mesh.ordinal=12345;
    Word(e+0x78)=P(&mesh);
    U dirty=e+0x60;
    Word(Word(dirty)+4)=Word(dirty+4);
    Word(Word(dirty+4))=Word(dirty);
    Word(dirty)=Word(dirty+4)=dirty;
    Run(d.probe);
    using armycreate::Show;
    Show(spec.calls);Show(spec.last);Show(Word(dirty)!=dirty);
    for (U i:{0x7c,0x80,0x84}) Show(Word(e+i));
    for (U j=1;j<=13;++j) {
        Run("inspect("+std::to_string(j)+")");
        for (auto* key:{"bx","by","bz","dx","dy","dz"}) {
            Call(0x46f8c0,{},{L,P(key)});
            Show(Word(Word(L+0x20)-4));
            Call(0x426690,{},{L,1});
        }
        Call(0x46f8c0,{},{L,P("picked")});
        U arg[2]{attached,U(-1)},position[3]{};
        for (U flag:{0,1}) Show(Call(0x77fd00,{P(arg),0,0,0,0,e},{flag}));
        Verify(Call(0x77fd80,{P(arg),e,0,0,P(position)})==P(position));
        for (U value:position) Show(value);
        Call(0x426690,{},{L,1});
    }
    Word(e+0x78)=0;
}
} // namespace entitymeshlua
int main(int argc,char** argv) {
    return freshscript::Cases<entitymeshlua::Trial>(argc,argv,
        {0x5046e0,0x1066630,0x773c90,0x773ee0,0x7742c0,0x774420,
         0x774d50,0x775dc0,0x77b450,0x77c420,0x77c5b0},entitymeshlua::Play);
}
