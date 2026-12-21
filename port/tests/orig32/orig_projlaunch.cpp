#include "projectile_world.h"

namespace projlaunch {
struct Original : OriginalWorld {
    void Step(const Sample& v) {
        Check(!vm.Run("result=''"));
        Configure(v);
        for (U e:{owner.Entity(),launcher.Obj()}) {
            std::memcpy(reinterpret_cast<void*>(e+0xa8),v.origin,12);
            std::memcpy(reinterpret_cast<void*>(e+0xc4),v.prev,12);
        }
        std::memcpy(reinterpret_cast<void*>(target.Obj()+0xa8),v.goal,12);
        Word(target.Obj()+0x14c)=v.layer;
        Word(P(parent)+0x368)=v.launcher==2?owner.Entity()+4:0;
        U launchers[]{launcher.Obj(),owner.Entity(),P(parent),P(parent)};
        U from=launchers[v.launcher];
        Word(from+0x190)=0x1522+v.index;
        U aim[8]{v.kind==3?1:v.kind,v.kind==1?target.Obj()+4:0,0,
                 Bits(v.goal[0]),Bits(v.goal[1]),Bits(v.goal[2]),U(-1),U(v.mobile)};
        auto spawn=[&](U type) {
            U text[7]{};
            SetText(P(text),v.type);
            return Call(0x7908b0,{0,0,0,0,P(v.pose),type},
                        {sim,v.army<2?armies[v.army]:0,from,Bits(v.damage),Bits(v.radius),
                         text[0],text[1],text[2],text[3],text[4],text[5],text[6],P(aim),U(v.friendly),2});
        };
        Check(!spawn(0));
        U e=spawn(bp);
        Check(e);
        auto read=[&](U offset) { return Word(e+offset); };
        U id=read(0x190);
        Check(Find(id)==e && read(0x1a8)==(v.army<2?armies[v.army]:0) && read(0x5c)==0x400);
        Check(!std::strcmp(Text(e+0x370),v.type) && read(0x390)==bp);
        for (U offset:{0x1ac,0x98,0xb4}) Check(!std::memcmp(reinterpret_cast<void*>(e+offset),v.pose,28));
        Check((read(0x1a0)&255) && (read(0x188)&255));
        Check(Call(0x7895c0,{e})==(v.launcher==3?0:v.launcher?owner.Entity():launcher.Obj()));
        Show(U(vm.Top()));Call(0x426690,{},{vm.Get(),U(vm.Top())});
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::printf("[%s]",reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        Show(id);Show(read(0x14c));Show((read(0x1a0)>>8)&255);Show(bool(read(0x40)));
        U queue=sim+0xac8;
        Show(Word(queue+0x1c));if (Word(queue+0x1c)) Check(Word(Word(Word(queue+0x10)))==e);
        for (U off:{0x7c,0x80,0x84,0x8c,0x90}) Show(read(off));
        for (U addr=0x2d0;addr<=0x350;addr+=4) Show(read(addr));
        Show(read(0x358));
        U flags=0;
        for (U i=0;i<13;++i) flags|=(read(0x3a4+i)&255)<<i;
        Show(flags);Show(read(0x3b4));Show(bool(read(0x3b8)));
        for (U off:{0x3c0,0x3c4,0x3c8,0x3cc}) Show(read(off));
        Show(read(0x3d0)&255);
        Show(stream[624]);Show(stream[626]&255);Show(stream[625]);
        if (v.index%13==0) {
            U entry[3]{id,Word(from+0x190),Bits(v.radius)};
            Call(0x790850,{P(entry)},{sim});
        }
        U end=Word(camera+8);
        Show((end-Word(camera+4))/12);
        if (end!=Word(camera+4)) {
            U copy[3]{};
            Check(Call(0x7902c0,{0,0,end-12},{end,P(copy)})==P(copy+3));
            Poses(copy,3);
        }
        Word(queue+0x18)=Word(queue+0x1c)=0;
        Call(0x789d90,{0,e},{1});
        Call(0x408ec0,{0,stage});
        Check(!Find(id) && Word(head)==head);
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
