#include "bvser.h"
#include "calendar.h"
#include "frustum.h"
#include "../scenelight_fixture.h"

namespace light_scene {
using bvser32::Word;
static U __stdcall ThreadId() { return 42; }
static U __stdcall Millis() { return millis; }
static int __cdecl Ignore(void*) { return 0; }
static const Vector4* data;
static U count;
static void __stdcall Upload(const Vector4* p,U n) { count=n; data=p; }

struct Original {
    static constexpr U controller=0x18ed408,pool=controller+4;
    U player[0x500/4]{},army[23]{},armyAddress=P(army);
    U nil[6]{},entry[6]{},entity[16]{},model[78]{},pose[40]{},bone[25]{};
    Original() {
        calendar32::fileTime=116444736000000000ULL+uint64_t(seconds)*10000000;
        Call(0x10630c0);
        Call(0x1088460);
        Word(0x15a04f8)=Bits(1.f);
        Word(0x18ca63c)=P(player);
        player[0x408/4]=P(&armyAddress);
        player[0x60/4]=P(nil);
        nil[5]=0x100;
        nil[1]=P(nil);
        entry[0]=entry[1]=entry[2]=P(nil);
        entry[3]=owner;
        entry[4]=P(entity);
        entity[0x2c/4]=P(model);
        *reinterpret_cast<unsigned char*>(P(model)+0xcb)=1;
        model[0xe0/4]=P(pose);
        pose[0x80/4]=1;
        pose[0x34/4]=P(bone);
    }
    ~Original() { Call(0x10ba790); Call(0x1098fb0); }
    U Allocate() { return Call(0x9d3f40,{0,controller}); }
    void Clear() { Call(0x9d3ea0); }
    U Create(Vector3 p,Vector3 d,float radius,int index,int tick,bool alternate) {
        player[0x474/4]=tick;
        if (alternate) return Call(0x9d41c0,{U(index),P(&d),0,0,0,controller},{P(&p),Bits(radius)});
        return Call(0x9d41e0,{0,0,0,0,0,controller},{P(&p),P(&d),Bits(radius),U(index)});
    }
    void Edit(U id,Vector3 p,Vector3 d,float radius,int index,U owner,int bone) {
        Call(0x9d4480,{0,0,0,0,0,P(&p)},{controller,id});
        Call(0x9d4590,{0,0,0,0,0,id},{controller,P(&d)});
        Call(0x9d4610,{0,0,0,0,0,controller},{id,Bits(radius)});
        Call(0x9d4720,{0,0,0,0,0,id},{controller,U(index)});
        Call(0x9d4230,{0,0,0,0,0,id},{controller,owner,U(bone)});
    }
    void Set(const Light& v,int tick) {
        player[0x474/4]=tick;
        Call(0x9d4290,{0,0,0,0,0,P(&v.position)},
            {v.id,P(&v.direction),Bits(v.radius),U(v.index),Bits(v.fadeIn),Bits(v.duration),
             Bits(v.fadeOut),v.entity,U(v.bone)});
    }
    void Remove(U id) { Call(0x9d47a0,{0,0,0,0,0,id}); }
    void Update(int tick,float fraction,float range,bool visible,bool attached,Pose root,Pose child) {
        player[0x474/4]=tick;
        player[0x47c/4]=Bits(fraction);
        player[0x4c0/4]=visible?0u:~0u;
        nil[1]=attached?P(entry):P(nil);
        std::memcpy(model+0xa0/4,&root,sizeof root);
        std::memcpy(bone,&child,sizeof child);
        planes32::Frustum f;
        Volume(f,range);
        Call(0x9d4860,{},{P(&f)});
        count=0;
        Call(0x9d51b0);
        Print(count);
        for (U j=0;j<count;++j) Print(data[j]);
    }
    void Visit(U id) {
        bool active=Call(0x9d5540,{0,0,0,0,pool},{id})&255;
        Print(U(active));
        if (!active) return;
        U p=Word(Word(0x18ed414)+12*id);
        if (p) Sample(*reinterpret_cast<Vector3*>(p+4),*reinterpret_cast<Vector3*>(p+0x10),
                      floats::FromBits(Word(p+0x34)),floats::FromBits(Word(p+0x20)),
                      Word(p+0x50),bool(Word(p+0x40)&0xff00));
    }
};
} // namespace light_scene

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    calendar32::Prepare();
    SetImport(0x10c5588,reinterpret_cast<void*>(light_scene::ThreadId));
    SetImport(0x10c55a8,reinterpret_cast<void*>(light_scene::Millis));
    HookJump(0xefdfec,reinterpret_cast<void*>(light_scene::Ignore));
    HookJump(0x45f8a0,reinterpret_cast<void*>(light_scene::Upload));
    return light_scene::Run<light_scene::Original>(argc>1?std::atoi(argv[1]):512);
}
