#include "frustum.h"
#include "../effectview_fixture.h"

static uint32_t& Word(uint32_t p) { return *reinterpret_cast<uint32_t*>(p); }

namespace fxview {
struct Observer {
    U pad[0x360/4]{};
    planes32::Frustum world;
    float lod;
    gpg::Vector4 width,scaled,pixel;
    U tail[5]{};
};
static_assert(sizeof(Observer)==0x568);

struct Original {
    Observer cameras[2];
    U sim[0xb70/4]{},manager[6]{0x136ffa4,P(sim)};
    U armyMethods[9]{},army[2]{P(armyMethods)},armies[1]{P(army)};
    U reconMethods[5]{},recon[2]{P(reconMethods)};
    U beam[0x254/4]{0x136dd24},bp[0x80/4]{},trail[0x178/4]{0x1370e84};
    U beamParams[21]{},trailParams[6]{},textures[2]{};
    static U __thiscall Recon(U self) { return Word(self+4); }
    static U __thiscall Visible(U self,const Vec* p,U mask) {
        return Fog(Word(self+4),*p,mask) ? 8:0;
    }
    Original() {
        armyMethods[8]=P(reinterpret_cast<void*>(Recon));
        army[1]=P(recon);
        reconMethods[4]=P(reinterpret_cast<void*>(Visible));
        sim[0x938/4]=P(armies);sim[0x93c/4]=P(armies)+4;
        beam[0x3c/4]=trail[0x3c/4]=P(manager);
        beam[0x48/4]=P(beamParams);
        trail[0x48/4]=P(trailParams);
        trail[0xc0/4]=P(textures);
        trail[0x150/4]=P(bp);
        bp[0x7c/4]=1;bp[0x2c/4]=Bits(7.f);
        trailParams[3]=Bits(-1.f);
        for (U i=0;i<4;++i) trail[0xe0/4+5*i]=Bits(1.f);
    }
    void Tick(const Frame& d) {
        sim[0x920/4]=recon[1]=d.tick;
        sim[0xb20/4]=P(cameras);
        sim[0xb24/4]=P(cameras+d.count);
        for (U i=0;i<d.count;++i) d.CameraAt(cameras[i],i);
        sim[0x9e0/4]=d.focus ? 0:~0u;
        beam[0x14c/4]=d.attached;
        beamParams[20]=Bits(d.cutoff);
        beam[0x24c/4]=d.separate;
        for (U j=0;j<2;++j) {
            std::memcpy(beam+0x194/4+7*j,&d.a[j],12);
            std::memcpy(beam+0x1cc/4+7*j,&d.b[j],12);
            std::memcpy(beam+0x1f8/4+3*j,&d.offset[j],12);
        }
        Call(0x736d40,{0,P(beam)});
        Emit(beam[0x154/4]);Emit(beam[0x250/4]&255);
        trail[0x14c/4]=d.attached;
        bp[0x3c/4]=Bits(d.cutoff);
        std::memcpy(trailParams,&d.offset[0],12);
        Emit(Call(0x757040,{},{P(trail)})&255);
        trail[0x14c/4]=0;
        Call(0x757630,{0,P(trail)});
        Emit(trail[0x164/4]);Emit((trail[0x174/4]>>8)&255);
        Emit(trail[0x154/4]);Emit(trail[0x158/4]);
        U list=sim[0x9e4/4];
        Emit(list!=0);
        if (!list) return;
        Emit((Word(list+0x28)-Word(list+0x24))/0xcc);
        for (U p=Word(list+0x24);p!=Word(list+0x28);p+=0xcc) {
            Emit(Word(p+0x10));Emit(Word(p+0x6c));Emit(Word(p+0x84));Emit(Word(p+0xc8)&255);
        }
        Emit((Word(list+0x18)-Word(list+0x14))/0x5c);
        for (U p=Word(list+0x14);p!=Word(list+0x18);p+=0x5c) {
            Emit(Word(p));Emit(Word(p+0x30));
        }
        Call(0x429250,{0,sim[0x9e8/4]});
        sim[0x9e4/4]=sim[0x9e8/4]=0;
    }
};
} // namespace fxview

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    static unsigned stats[16]{};
    Word(0x18f8ee8)=P(stats);
    return fxview::Cases<fxview::Original>(argc,argv);
}
