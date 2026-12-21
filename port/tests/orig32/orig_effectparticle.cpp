#include "frustum.h"
#include "../effectparticle_fixture.h"

namespace fxparticle {
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
struct Camera {
    U pad[0x360/4]{};
    planes32::Frustum world;
    float lod;
    gpg::Vector4 width,scaled,pixel;
    U tail[5]{};
};
static_assert(sizeof(Camera)==0x568);

struct Original {
    Camera cameras[2];
    U sim[0xb70/4]{},manager[3]{},methods[16]{};
    U armyMethods[9]{},army[2]{P(armyMethods)},armies[1]{P(army)};
    U reconMethods[5]{},recon[2]{P(reconMethods)};
    static U __thiscall Recon(U self) { return Word(self+4); }
    static U __thiscall Visible(U self,const Vec* p,U mask) {
        return Fog(Word(self+4),*p,mask) ? 8:0;
    }
    U data[0x71c/4]{},params[26]{},textures[3]{},bp[0x330/4]{};
    U map[0x1540/4]{},height[3]{};
    static U __thiscall GetSim(U self) { return Word(self+4); }
    static void __thiscall Destroy(U self,U) { Word(self+8)=1; }

    explicit Original(Trial& t) {
        Call(0x411580,{t.Seed(),0,0x18cbcc8});
        manager[0]=P(methods);manager[1]=P(sim);
        methods[1]=P(reinterpret_cast<void*>(GetSim));
        methods[15]=P(reinterpret_cast<void*>(Destroy));
        sim[0x8d0/4]=P(map);
        armyMethods[8]=P(reinterpret_cast<void*>(Recon));
        army[1]=P(recon);
        reconMethods[4]=P(reinterpret_cast<void*>(Visible));
        sim[0x938/4]=P(armies);sim[0x93c/4]=P(armies)+4;
        height[0]=P(t.heights);height[1]=height[2]=Trial::width;
        map[0]=P(height);map[0x1534/4]=t.Water();map[0x1538/4]=Bits(1.f);
        data[0]=0x136e14c;
        data[0x3c/4]=P(manager);
        data[0x40/4]=t.Army();
        data[0x48/4]=P(params);
        data[0xc0/4]=P(textures);
        data[0x660/4]=P(bp);
        bp[0x328/4]=U(t.params[25]);bp[0x318/4]=t.Distortion();
        std::memcpy(params,t.params,sizeof params);
        std::memcpy(data+0xe0/4,&t.matrix,sizeof t.matrix);
        Call(0x73cfc0,{},{P(data)+0x66c});
        Call(0x73d9a0,{0,P(data)});
        for (U j=0;j<27;++j) {
            U curve=P(data)+0x150+j*0x30;
            Word(curve+16)=P(t.keys[j]);
            Word(curve+20)=Word(curve+24)=P(t.keys[j]+t.count[j]);
        }
        if (t.k%12==0) data[0x668/4]=26;
    }
    ~Original() { Call(0x4c9c10,{},{P(data)+0x66c}); }
    static void Particle(U p) {
        for (U i=0;i<28;++i) Emit(Word(p+4*i));
        for (U i=31;i<35;++i) Emit(Word(p+4*i));
        Emit(Word(p+0x8c)&65535);
    }
    bool Tick(const Trial& t,U j) {
        sim[0x920/4]=recon[1]=j;
        sim[0xb20/4]=P(cameras);
        sim[0xb24/4]=P(cameras+t.CameraCount(j));
        for (U i=0;i<t.CameraCount(j);++i) t.Camera(cameras[i],j,i);
        if (j==8) { params[18]=Bits(1.125f);data[0x718/4]&=~255u; }
        if (!j) Particle(P(data)+0x66c);
        Call(0x73f320,{0,P(data)});
        Emit(manager[2]);Emit(Word(0x18cc688));Emit(params[3]);Emit(params[22]);
        Emit(data[0x664/4]);Emit(data[0x668/4]);Emit(data[0x6fc/4]);Emit(data[0x700/4]);
        if (data[0x718/4]&255) Particle(P(data)+0x66c);
        U list=sim[0x9e4/4];
        Emit(list ? (Word(list+8)-Word(list+4))/0x90:0);
        if (list) {
            for (U p=Word(list+4);p!=Word(list+8);p+=0x90) Particle(p);
            Call(0x429250,{0,sim[0x9e8/4]});
            sim[0x9e4/4]=sim[0x9e8/4]=0;
        }
        Emit(data[0x704/4]);Emit((data[0x718/4]>>8)&255);
        Vec probe=t.WaterProbe(j);
        Call(0x73dd50,{0,0,0,0,P(data),P(&probe)});
        Emit(Bits(probe.y));
        return manager[2]!=0;
    }
};
} // namespace fxparticle

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    static unsigned stats[16]{};
    Call(0x1068d70);
    fxparticle::Word(0x18f8ebc)=P(stats);
    return fxparticle::Cases<fxparticle::Original>(argc,argv);
}
