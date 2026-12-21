#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../effectcalls_fixture.h"

namespace effectcalls {
using namespace aibrain32;
struct Original {
    static inline Original* self;
    script32::State vm;
    Sim sim;
    unit32::Entity left,right;
    U named[12]{},army=P(named);
    U methods[18]{},manager=P(methods),fx[16]{},beam[12]{};
    static U __thiscall At(void*,U e,const char* name,int army,bool flag) {
        return Record('e',e==self->right.Obj(),0,name,army,flag) ? P(self->fx):0;
    }
    static U __thiscall On(void*,U e,const char* name,int army,bool flag) {
        return Record('o',e==self->right.Obj(),0,name,army,flag) ? P(self->fx):0;
    }
    static U __thiscall Attached(void*,U e,int bone,const char* name,int army,bool flag) {
        return Record('a',e==self->right.Obj(),bone,name,army,flag) ? P(self->fx):0;
    }
    static U __thiscall Trail(void*,U e,int bone,const char* name,int army,bool flag) {
        return Record('t',e==self->right.Obj(),bone,name,army,flag) ? P(self->fx):0;
    }
    static U __thiscall Detached(void*,U e,int bone,const char* name,int army,bool flag) {
        return Record('d',e==self->right.Obj(),bone,name,army,flag) ? P(self->fx):0;
    }
    static U __thiscall Lookup(void*,const stats32::Text* id) {
        auto* name=id->c_str();
        std::printf(" [%s]",name);
        return std::strcmp(name,"missing") ? P(self->beam):0;
    }
    static U __thiscall Beam(void*,U a,int first,U b,int last,U bp,int army) {
        Check(a==self->left.Obj() && b==self->right.Obj());
        return Pair(first,last,army,!!bp) ? P(self->fx):0;
    }
    static U __thiscall Directed(void*,const float* p,const float* dir,const char* name,int army,bool flag) {
        Parameters(0,p,3);
        Parameters(3,dir,3);
        return Record('v',0,0,name,army,flag) ? P(self->fx):0;
    }
    struct Position { float values[3]; };
    static void __thiscall Particle(void*,Position pos,const stats32::Text* texture,
                                    const stats32::Text* ramp,float size,float lifetime,int army) {
        Light(pos.values,texture->c_str(),ramp->c_str(),size,lifetime,army);
    }
    static U __thiscall CustomBeam(void*,const U* p) {
        Parameters(0,reinterpret_cast<const float*>(p+3),3);
        Parameters(3,reinterpret_cast<const float*>(p+6),3);
        Parameter(6,reinterpret_cast<const float*>(p)[11]);
        Parameter(16,reinterpret_cast<const float*>(p)[10]);
        const auto& texture=*reinterpret_cast<const stats32::Text*>(p+12);
        return Record('x',p[0]==self->left.Obj(),int(p[1]),texture.c_str(),int(p[2]),true) ? P(self->fx):0;
    }
    static U __thiscall NewBeam(void*,U bp,int army) {
        return Pair(-1,-1,army,!!bp) ? P(self->fx):0;
    }
    static void __thiscall Follow(void*,U e) { std::printf(" F%d",e==self->right.Obj()); }
    static void __thiscall FollowBone(void*,U e,int bone) {
        std::printf(" B%d/%d",e==self->right.Obj(),bone);
    }
    U slots[17]{},old=0;
    static float __thiscall Get(void*,U slot) { return Parameter(slot); }
    static void __thiscall Set(void*,U slot,float value) { Parameter(slot,value); }
    static void __thiscall SetRange(void*,U slot,const float* p,U n) { Parameters(slot,p,n); }
    Original() {
        self=this;
        methods[3]=P(reinterpret_cast<void*>(Attached));
        methods[4]=P(reinterpret_cast<void*>(Detached));
        methods[6]=P(reinterpret_cast<void*>(At));
        methods[7]=P(reinterpret_cast<void*>(On));
        methods[5]=P(reinterpret_cast<void*>(Directed));
        methods[8]=P(reinterpret_cast<void*>(NewBeam));
        methods[9]=P(reinterpret_cast<void*>(CustomBeam));
        methods[10]=P(reinterpret_cast<void*>(Beam));
        methods[11]=P(reinterpret_cast<void*>(Beam));
        methods[12]=P(reinterpret_cast<void*>(Trail));
        methods[13]=P(reinterpret_cast<void*>(Particle));
        sim.rules.vt[21]=P(reinterpret_cast<void*>(Lookup));
        named[2]=6;
        auto& title=*reinterpret_cast<stats32::Text*>(named+3);
        std::strcpy(title.small,"ARMY_7");
        title.size=6;
        title.capacity=15;
        sim.data[0x938/4]=P(&army);
        sim.data[0x93c/4]=P(&army)+4;
        sim.data[0x8c8/4]=P(&manager);
        Call(0xecd720,{},{vm.Get(),P(&sim)});
        Apply(vm);
        blueprint32::Run(vm,init);
        for (U e:{left.Obj(),right.Obj(),P(fx)}) {
            Call(0x4fb060,{},{e});
            if (e!=P(fx)) unit32::SetupEntity(e);
            scripttask32::Attach(vm,e,e==left.Obj()?"left":e==right.Obj()?"right":"handle");
        }
        Word(left.Obj()+0xa8)=Bits(13.375f);Word(left.Obj()+0xb0)=Bits(-.125f);
        Word(right.Obj()+0xac)=Bits(6.25f);Word(right.Obj()+0xb0)=Bits(22.5f);
        old=fx[0];
        slots[7]=reinterpret_cast<U>(Get);
        slots[12]=reinterpret_cast<U>(Set);
        slots[13]=reinterpret_cast<U>(SetRange);
        slots[15]=reinterpret_cast<U>(Follow);
        slots[16]=reinterpret_cast<U>(FollowBone);
        fx[0]=P(slots);
    }
    ~Original() {
        fx[0]=old;
        for (U e:{left.Obj(),right.Obj(),P(fx)}) Call(0x4fb400,{},{e});
        Call(0xecd720,{},{vm.Get(),0});
        self=nullptr;
    }
    std::string Play(const std::string& s) { blueprint32::Run(vm,s);return Result(vm); }
};

inline void Setup() {
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    // Supply the boot-time invalid-position sentinel before the first batch.
    Word(0x18cebbc)=0x7fc00000;
    Word(0x18f9ab8)=0;
    U stop=Word(0x152933c);
    for (U v:{0x10771f0,0x1077200,0x1077210,0x1077220,0x1077230,
              0x1077900,0x1077910,0x1077920,0x1077930,0x1077940,0x1077950,0x1077960,0x1077970,
              0x1077980,0x1077990,0x10779a0,0x10779b0,0x10779c0}) Call(v);
    for (U f=Word(0x152933c);f!=stop;f=Word(f+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                    reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
}
} // namespace effectcalls

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    effectcalls::Setup();
    return effectcalls::Cases<effectcalls::Original>(argc,argv);
}
