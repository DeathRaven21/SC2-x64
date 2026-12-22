#include "projectile_view.h"
#include "../projectileicons_fixture.h"

namespace projectileview {
static U __thiscall ViewCamera(U* self) { return self[1]; }
static float __thiscall Distance(float* self) { return self[2]; }
static U __thiscall Category(U* self,const char* name) {
    Check(!std::strcmp(name,"PROJECTILE"));
    return self[1];
}
struct Host : Scene {
    U vt[55]{},world[3]{},rules[2]{},bits[6]{};
    U owners[3]{},armies[3][0x300/4]{},grids[3][2][12]{};
    std::int8_t cells[3][2][mapSize*mapSize/4]{};
    void Draw(const IconView& v) {
        Apply(v);
        vt[2]=P(reinterpret_cast<void*>(ViewCamera));
        vt[0x50/4]=P(reinterpret_cast<void*>(Distance));
        vt[0xc8/4]=P(reinterpret_cast<void*>(Category));
        world[0]=P(vt);
        world[1]=P(&camera);
        world[2]=Bits(v.distance);
        camera.world.planes.InsertRange(camera.world.planes.mStart,v.planes,v.planes+6);
        camera.world.Rebuild();
        session[0x30/4]=P(rules);
        rules[0]=P(vt);
        rules[1]=P(bits);
        bits[4]=P(&v.mask);
        bits[5]=bits[4]+4;
        session[0x408/4]=P(owners);
        session[0x40c/4]=P(owners+3);
        session[0x4c0/4]=v.focus;
        session[0x4c4/4]=1;
        Flag(0x15268bb,v.fog);
        for (U j=0;j<3;++j) {
            auto* a=armies[j];
            owners[j]=P(a);
            a[0]=j;
            a[0x264/4]=P(session);
            a[0x100/4]=P(&v.allies[j]);
            a[0x104/4]=P(&v.allies[j])+4;
            a[0x160/4]=v.colors[j];
            for (U k=0;k<2;++k) {
                U* g=grids[j][k];
                a[0x40/4+2*k]=P(g);
                g[1]=P(cells[j][k]);
                g[8]=2u<<k;
                g[2]=g[3]=mapSize/g[8];
                for (U n=0;n<g[2]*g[3];++n) cells[j][k][n]=std::int8_t(v.Cell(j,k,n));
            }
        }
        for (U j=0;j<v.count;++j) {
            raw[j][0x180/4]=owners[j%3];
            raw[j][0x124/4]=v.layers[j];
            bp[j][0x5c/4]=j;
            bp[j][0x1ec/4]=Bits(v.sizes[j]);
            Flag(P(bp[j])+0x1f0,v.ignore[j]);
        }
        sheet[3]=v.w;
        sheet[4]=v.h;
        Flag(0x1526678,v.enabled);
        Flag(0x1526679,v.glow);
        Flag(0x152667a,v.yellow);
        Word(0x152667c)=Bits(v.lod);
        Word(0x1526680)=Bits(v.glowMin);
        Word(0x1526684)=Bits(v.glowMax);
        Word(0x1526688)=Bits(v.period);
        Word(0x18ca5e8)=0;
        for (int t=0;t<3;++t) {
            Call(0xa66200,{0,P(world)},{P(session),P(&batch),Bits(v.fraction),Bits(v.elapsed)});
            Print(Word(0x18ca5e8));
        }
    }
};
} // namespace projectileview

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    projectileview::Prepare();
    return projectileview::Run<projectileview::Host>(argc,argv);
}
