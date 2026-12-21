#include "orig32.h"
#include "../modelsight_fixture.h"
#include <cstring>

namespace modelsight {
struct Original {
    U player[0x500/4]{},armies[4][0x300/4]{},grids[4][2][12]{},list[4]{},actor[64]{},entity[0x200/4]{};
    std::int8_t cells[4][2][width*height/4]{};
    static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

    explicit Original(const Sample& s) {
        player[0x408/4]=P(list);
        player[0x40c/4]=P(list+4);
        player[0x4c0/4]=s.focus;
        player[0x4c4/4]=s.local;
        Byte(0x15268bb)=s.fog;
        for (U i=0;i<4;++i) {
            auto& a=armies[i];
            list[i]=P(a);
            a[0]=i;
            a[0x264/4]=P(player);
            a[0x1e0/4]=!s.active[i];
            a[0x100/4]=P(&s.allies[i]);
            a[0x104/4]=P(&s.allies[i])+4;
            if (!s.enabled[i]) continue;
            for (U k=0;k<2;++k) {
                U* g=grids[i][k];
                a[0x40/4+2*k]=P(g);
                U step=2<<k;
                g[1]=P(cells[i][k]);
                g[2]=width/step;
                g[3]=height/step;
                g[8]=step;
                for (U j=0;j<g[2]*g[3];++j) cells[i][k][j]=s.Value(i,k,j);
                U control[]{0,1,1},share[2]{};
                a[0x44/4+2*k]=P(control);
                Check(Call(k ? 0xaa6460 : 0xaa6480,{P(share),P(a)})==P(share));
                Check(share[0]==P(g) && share[1]==P(control) && control[1]==2);
                Call(0x601420,{P(share)});
                Check(control[1]==1);
                a[0x44/4+2*k]=0;
                U point[]={U(s.x),U(s.z)};
                bool hit=U(s.x)<g[2] && U(s.z)<g[3] && cells[i][k][U(s.z)*g[2]+U(s.x)]!=0;
                Check(bool(Call(0x67aa70,{0,P(g),U(s.x),0,U(s.z)})&255)==hit);
                Check(bool(Call(0x67aaa0,{P(point),0,P(g)})&255)==hit);
            }
        }
        entity[0xc/4]=P(player);
        entity[0x2c/4]=s.hasModel?P(actor):0;
        entity[0x124/4]=s.layer;
        entity[0x1a8/4]=s.id;
        Byte(P(entity)+0x1bb)=s.shown;
        std::memcpy(entity+0x80/4,s.pos,sizeof s.pos);
    }
    bool Cell(U army,U mask,int x,int z) {
        return Call(0xaa26e0,{0,U(z)},{list[army],U(x),mask})&255;
    }
    bool At(U army,U mask,const float* p) {
        return Call(0xaa3130,{0,0,0,0,P(p),list[army]},{mask})&255;
    }
    bool Area(U army,const float* rect) {
        return Call(0xaa2b20,{0,P(rect+2),0,0,P(rect),list[army]})&255;
    }
    bool Cells(U army,U mask,const int* vision,const int* water) {
        return Call(0xaa28a0,{},{list[army],P(vision),P(water),mask&1,(mask>>1)&1})&255;
    }
    static void __thiscall Drop(U p,U release) {
        Check(release==1);
        Byte(p+0x1b9)=0;
    }
    bool ReleaseProp() {
        U table[]{P(reinterpret_cast<void*>(Drop))};
        entity[0]=P(table);
        Byte(P(entity)+0x1b9)=1;
        Call(0xaac970,{},{P(entity)});
        return !Byte(P(entity)+0x1b9);
    }
    bool Hidden(U mode) {
        entity[0x120/4]=mode;
        return Call(0xaac440,{},{P(entity)})&255;
    }
    bool Update(U mode,bool enabled) {
        entity[0x120/4]=mode;
        Byte(P(entity)+0x161)=enabled;
        Call(0xaac560,{0,P(entity)});
        bool shown=Byte(P(entity)+0x1bb)!=0;
        if (entity[0x2c/4]) Check(bool(Byte(P(actor)+0x9c))!=shown);
        return shown;
    }
};
} // namespace modelsight
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return modelsight::Run<modelsight::Original>(argc,argv);
}
