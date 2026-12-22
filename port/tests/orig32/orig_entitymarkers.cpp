#include "fresh_model.h"
#include "../entitymarkers_fixture.h"

namespace entitymarkers {
static void Sounds(U m) {
    Show(m ? Word(m+8):0);
    if (m) {
        U end=Word(m+4),p=Word(end);
        while (p!=end) {
            Name(platoon32::Text(p+12));Name(platoon32::Text(p+40));
            Call(0x60bfc0,{0,0,0,0,P(&p)});
        }
    }
}
static void Play(U sim,const Trial& d) {
    U rules=Word(sim+0x8cc),army=Word(Word(sim+0x938));
    spawn32::Creation data{};
    data.army=army;data.bp=Call(0x5b6f60,{0,rules},{0});
    Verify(data.bp);
    data.pose[0]=1;data.pose[4]=d.x;data.pose[6]=d.z;
    data.flag24=1;data.flag25=1;data.mode=1;data.flag30=1;
    auto actor=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
    Verify(actor);
    freshscript::Model mesh(actor,"/test/mesh.scm");
    Run(d.probe);
    auto lookup=[&](U id) { return Call(0x76ce10,{0,0,0,0,Word(sim+0x9cc)},{id}); };
    for (U id:{0x50000000u,0x50000001u,0x50000002u,0x5ff00000u,0x5ff00001u}) {
        U e=lookup(id);
        Verify(e);
        Show(Word(e+0x190));Show(Word(e+0x1a8) ? Word(Word(e+0x1a8)+8):~0u);
        Sounds(Word(e+0x178));
    }
    U start=Word(sim+0xa6c),end=Word(sim+0xa70);
    Verify((end-start)%60==0);
    Show((end-start)/60);
    for (U p=start;p<end;p+=60) {
        Name(platoon32::Text(p));Show(Word(p+28));
        if (Word(p+28)==1) {
            Show(Word(p+32));Show(Word(p+36));Show(Word(p+40));
            Show(Word(p+48));Show(Word(p+52)&255);
        }
    }
    U a=lookup(0x5ff00000u),pose=Word(Word(actor+0x82c));
    Verify(a && pose && (Word(pose+0x38)-Word(pose+0x34))/100==d.bones);
    auto state=[&] {
        for (U i=0;i<d.bones;++i) Show(Word(Word(pose+0x34)+100*i+0x60)&255);
        Show(Word(sim+0xae8)==a+0x60);
        Sounds(Word(a+0x178));
    };
    state();
    for (auto* step:d.steps) {
        U old[]={Word(a+0x178),Word(a+0x17c)};
        if (old[1]) ++Word(old[1]+4);
        Call(0x75c730,{a});
        Run(step);
        Show(old[0]==Word(a+0x178));
        Sounds(old[0]);
        Call(0x6124c0,{P(old)});
        state();
    }
}
} // namespace entitymarkers

int main(int argc,char** argv) {
    return freshscript::Cases<entitymarkers::Trial>(argc,argv,
        {0x10783e0,0x77fa60,0x10784c0,0x1078610,0x7773d0,0x1080380,0x107b300,0x107bd40,0x107bd50},entitymarkers::Play);
}
