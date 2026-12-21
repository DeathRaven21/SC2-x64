#include "fresh_script.h"
#include "../scriptfocus_fixture.h"

namespace scriptfocus {
static void Play(U sim,const Trial& t) {
    U rules=Word(sim+0x8cc),armies=Word(sim+0x938),units[slots]{};
    for (U j=0;j<slots;++j) {
        spawn32::Creation spec{};
        spec.army=Word(armies);
        spec.bp=Call(0x5b6f60,{0,rules},{1});
        spec.pose[0]=1;spec.pose[4]=t.x+j*4;spec.pose[5]=t.spawnHeight;spec.pose[6]=t.z;
        spec.flag24=spec.flag25=spec.flag30=1;spec.mode=t.layer;
        units[j]=Call(0x87bd40,{0,0,0,0,P(&spec)},{1});
        Verify(units[j]);
    }
    U a=units[0];
    auto index=[&](U ref,U offset) {
        for (U i=0;i<slots;++i) if (ref==units[i]+offset) return i+1;
        return U(0);
    };
    auto& dirty=*reinterpret_cast<unsigned char*>(a+0x9b2);
    for (const auto* code:{&t.begin,&t.change,&t.finish}) {
        dirty=0;
        Run(*code);
        Show(index(Word(a+0x774),4));
        Show(index(Word(a+0x78c),12));
        Show(dirty);
        U first=Word(a+0x980),end=Word(a+0x984);
        Show((end-first)/4);
        for (U p=first;p<end;p+=4) {
            U hit=Word(p);
            Show(index(Word(hit),4));
            Show(Word(hit+8));
            Show(Word(hit+12));
        }
    }
}
} // namespace scriptfocus
int main(int argc,char** argv) {
    return freshscript::Cases<scriptfocus::Trial>(argc,argv,{0x107b0c0,0x107b110,0x107b120,0x107b130,0x107b140,0x107b250},scriptfocus::Play);
}
