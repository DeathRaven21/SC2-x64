#include "projectile_world.h"
#include "../weaponlaunch_fixture.h"

namespace projlaunch {
struct Original : OriginalWorld {
    static unsigned char& Byte(U a) { return *reinterpret_cast<unsigned char*>(a); }
    void Step(const Sample& v) {
        Shot s(v);
        Check(!vm.Run("result=''"));
        Configure(v);
        U from=owner.Entity();
        U pose[0x84/4]{},p=P(pose);
        Word(owner.Obj()+0x82c)=P(&p);
        Word(P(plane)+0xb4)=Bits(1.f);
        Word(from+0x190)=0x1522+v.index;
        Word(from+0x1a8)=v.army<2?armies[v.army]:0;
        std::memcpy(reinterpret_cast<void*>(from+0xa8),v.origin,12);
        std::memcpy(reinterpret_cast<void*>(from+0xc4),v.prev,12);
        std::memcpy(reinterpret_cast<void*>(from+0x1ac),v.pose,28);
        std::memcpy(reinterpret_cast<void*>(target.Obj()+0xa8),v.goal,12);
        Word(target.Obj()+0x14c)=v.layer;
        U weapon[0x1b0/4]{},w=P(weapon),data[0x3d0/4]{},b=P(data);
        U methods[0x90/4]{},attacker[0xb0/4]{P(methods)},a=P(attacker);
        U task[13]{},t=P(task);
        methods[0x88/4]=0x694bc0;
        Word(a+0xa0)=P(&t);Word(a+0xa4)=P(&t+1);
        Word(t+0x28)=w;
        Word(w+0x44)=sim;Word(w+0x48)=b;Word(w+0x50)=a;Word(w+0x54)=owner.Obj();
        Word(w+0x5c)=v.kind==3?1:v.kind;Word(w+0x60)=v.kind==1?target.Obj()+4:0;
        std::memcpy(reinterpret_cast<void*>(w+0x68),v.goal,12);
        Word(w+0x74)=U(-1);Word(w+0x78)=U(v.mobile);
        auto dir=s.invalid?Call(0x51c690):P(v.gravity);
        std::memcpy(reinterpret_cast<void*>(w+0x80),reinterpret_cast<void*>(dir),12);
        Word(w+0x8c)=Bits(s.speed);Word(w+0x90)=Bits(s.spread);
        Word(w+0xb0)=Bits(v.damage);Word(w+0xb4)=Bits(v.radius);
        SetText(w+0xf0,v.type);
        Byte(w+0x10e)=s.fixed;
        Word(b+0xdc)=Bits(s.limit);Word(b+0xe8)=Bits(s.muzzle);Word(b+0xec)=Bits(s.randomness);
        Word(b+0xf0)=Bits(s.reduce);Word(b+0xf4)=Bits(s.lifetime);Word(b+0xf8)=Bits(s.multiplier);
        Byte(b+0x12a)=v.friendly;Byte(b+0x13b)=s.listen;Byte(b+0x13f)=s.aim;
        Word(b+0x3bc)=U(s.salvo);

        Check(!Call(0x7df8e0,{0,0,U(s.bone)},{w}));
        Word(w+0x4c)=bp;
        U e=Call(0x7df8e0,{0,0,U(s.bone)},{w});
        Check(e);
        Call(0x4034a0,{0,w+0xf0});
        auto read=[&](U offset) { return Word(e+offset); };
        U id=read(0x190);
        Check(Find(id)==e && read(0x1a8)==Word(from+0x1a8));
        Check(!std::strcmp(Text(e+0x370),v.type) && read(0x390)==bp);
        Check(!read(0x2c8) || read(0x2c8)==t+0x1c);
        Show(bool(read(0x2c8)));
        Poses(reinterpret_cast<void*>(e+0x1ac),7);
        Show(U(vm.Top()));Call(0x426690,{},{vm.Get(),U(vm.Top())});
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::printf("[%s]",reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        Show(id);Show(read(0x14c));Show((read(0x1a0)>>8)&255);Show(bool(read(0x40)));
        U queue=sim+0xac8;
        Show(Word(queue+0x1c));
        for (U addr=0x2d0;addr<=0x350;addr+=4) Show(read(addr));
        Show(read(0x3a4)&255);Show(read(0x3b4));Show(bool(read(0x3b8)));
        Show(stream[624]);Show(stream[626]&255);Show(stream[625]);
        Word(queue+0x18)=Word(queue+0x1c)=0;
        Call(0x760110,{0,e});
        Check(Find(id)==e);
        Call(0x76ce40,{},{db});
        Call(0x408ec0,{0,stage});
        Check(!Find(id) && Word(head)==head && !Word(t+0x1c));
    }
};
} // namespace projlaunch
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    entityclass::Prepare(true);
    Call(0x10671e0);
    int rc=projlaunch::Cases<projlaunch::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}