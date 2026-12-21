#include "fresh_script.h"
#include "../stunarea_fixture.h"

namespace stunarea {
static void Play(U sim,const Trial& t) {
    U rules=Word(sim+0x8cc),armies=Word(sim+0x938),units[slots]{};
    for (U j=0;j<slots;++j) {
        spawn32::Creation spec{};
        spec.army=Word(armies+4*(j%2));
        spec.bp=Call(0x5b6f60,{0,rules},{1});
        spec.pose[0]=1;spec.pose[4]=t.x+j*4;spec.pose[5]=t.spawnHeight;spec.pose[6]=t.z;
        spec.flag24=spec.flag25=spec.flag30=1;spec.mode=t.layer;
        units[j]=Call(0x87bd40,{0,0,0,0,P(&spec)},{1});
        Verify(units[j]);
        *reinterpret_cast<unsigned char*>(units[j]+0x18e)=0;
    }
    U random=Word(sim+0x924);
    Call(0x411580,{t.seed,0,random});
    Run(t.run);
    Show(Word(random+0x9c0));
    for (auto u:units) {
        Show(Word(u+0x304));
        Show((Word(u+0x18c)>>16)&255);
    }
}
} // namespace stunarea
int main(int argc,char** argv) {
    return freshscript::Cases<stunarea::Trial>(argc,argv,{0x107b440},stunarea::Play);
}
