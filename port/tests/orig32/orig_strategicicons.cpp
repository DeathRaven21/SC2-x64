#include "bvser.h"
#include "prim_batch.h"
#include "../strategicicons_fixture.h"
#include <cstring>

namespace icons {
using floats::Bits;
using bvser32::Word;
static void __stdcall Bind(U texture) { Print(Word(Word(texture))); }
static bool __thiscall Mobile(U* bp) { return bp[1]!=0; }
static void Check(const Sample& t) {
    alignas(16) U raw[0x700/4]{},bp[0x200/4]{},record[13]{},state[0xac/4]{},
                  user[0x580/4]{},camera[0x564/4]{},armies[4][0x180/4]{};
    U textures[17][10]{},generic[16]{},owners[4]{},vt[5]{};
    for (U i=1;i<=16;++i) {
        textures[i][0]=i;
        textures[i][3]=width(i);
        textures[i][4]=height(i);
        if (i<=8) generic[(i-1)*2]=P(textures[i]);
        else if (i<=12) bp[0x178/4+(i-9)*2]=P(textures[i]);
    }
    vt[4]=P(reinterpret_cast<void*>(Mobile));
    bp[0]=P(vt);
    bp[1]=t.mobile;
    U ally=4,enemy=2;
    for (U i=0;i<4;++i) {
        owners[i]=P(armies[i]);
        armies[i][0]=i;
        armies[i][0x168/4]=armyColor[i];
    }
    armies[0][0x100/4]=P(&ally);
    armies[0][0x104/4]=P(&ally)+4;
    armies[0][0x120/4]=P(&enemy);
    armies[0][0x124/4]=P(&enemy)+4;
    user[0x408/4]=P(owners);
    user[0x4c0/4]=t.viewer?0:~0u;
    reinterpret_cast<unsigned char*>(user)[0x545]=t.teamColors;
    user[0x474/4]=U(t.tick);
    raw[0]=t.unit?0x13a094c:0x139f18c;
    raw[0x40/4]=U(t.damage);
    raw[0x180/4]=owners[t.owner];
    raw[0x698/4]=t.flags;
    raw[0x124/4]=t.layer;
    raw[0x128/4]=t.overlay ? P(textures[13]) : 0;
    record[0]=P(raw);
    record[1]=P(bp);
    std::memcpy(record+2,&t.position,12);
    record[7]=t.pauseTexture ? P(textures[14]) : 0;
    record[9]=t.stunTexture ? P(textures[15]) : 0;
    record[11]=U(t.allied)|(U(t.paused)<<8)|(U(t.stunned)<<16)|(U(t.hideBase)<<24);
    record[12]=t.faded;
    prim32::Geometry batch;
    batch.Reserve();
    std::memcpy(camera+0x9c/4,t.matrix,64);
    state[2]=Bits(t.viewport[0]);
    state[3]=Bits(t.viewport[1]);
    state[4]=P(user);
    state[5]=P(&batch);
    state[6]=P(camera);
    state[7]=Bits(t.fraction);
    state[8]=P(textures[16]);
    state[0x2c/4]=P(generic);
    std::memcpy(state+0x98/4,palette,sizeof palette);
    Word(0x15266e4)=Bits(t.blink);
    Word(0x15266ec)=Bits(t.duration);
    Word(0x1526714)=Bits(t.scale);
    U out[2]{};
    Call(0xa60340,{P(state),0,0,0,P(out)},{P(record),U(t.hovered)});
    Print(Word(out[0]));
    const U eligible=t.unit ? t.flags&8 : 1;
    Call(0xa60dc0,{P(record),P(record+5)},{eligible,U(t.hovered),U(t.selected),P(state)});
    Print(Word(record[5]));
    Call(0xa60ee0,{},{P(record),P(state)});
    lifebars::Result(0,0,batch.topology,batch.vertices.start,batch.vertices.size(),
                     batch.indices.start,batch.indices.size());
    batch.Cleanup();
}
} // namespace icons

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0x43a9d0,reinterpret_cast<void*>(icons::Bind));
    return icons::Run(argc,argv,icons::Check);
}
