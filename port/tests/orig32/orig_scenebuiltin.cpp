#include "bdf.h"
#include "spatial_entities.h"
#include "bvser.h"
#include "../scenebuiltin_fixture.h"

namespace scenebuiltin {
using bvser32::Word;
constexpr U table=0x18f2450;
U owner,current;
Case config;
U __cdecl System() { return 0x11223344; }
bool __stdcall Lookup(U system,const char* path,U handle) {
    Check(system==0x11223344 && !Word(handle));
    return Sound(path);
}
void __cdecl Custom(U item,int axis,float value) {
    Check(item==owner);Lines(true,axis,value);
}
void __thiscall Move(U object,int axis,float value) {
    Check(object==current);Lines(false,axis,value);
}
Bounds* __thiscall Get(U object,Bounds* out,int axis) {
    Check(object==current);
    Query(axis);
    *out=config.Limits(false);
    return out;
}
template<class T> U Address(T f) { return P(reinterpret_cast<void*>(f)); }

struct Original {
    Case c;
    U control[32]{},parent[58]{},button[32]{},item[1]{P(control)},child[1]{P(button)};
    U scene[17]{},animation[7]{},def[6]{},entries[1]{P(animation)};
    U methods[16]{},target[1]{P(methods)};
    Memory io;
    File file{io};
    explicit Original(Case test):c(test) {
        config=test;
        owner=P(parent);current=P(target);
        Call(0xb2c7d0,{0,0,0,0,table});
        control[16]=c.Kind()?owner:0;
        control[17]=P(scene);
        control[10]=P(child);control[11]=P(child+1);
        parent[10]=P(item);parent[11]=P(item+1);
        parent[2]=17;parent[4]=12;
        parent[21]=c.Kind();
        button[21]=7;
        io.data=scenemenu::Case{c.i}.Make();
        std::int64_t ticks=0;
        unsigned bytes=0;
        Check(!file.Load("fixture",ticks,bytes));
        parent[31]=P(file.Resolve(0,140));
        def[0]=P("Move");
        scene[6]=P(entries);scene[7]=P(entries+1);
        animation[0]=P(def);animation[1]=P(scene);animation[2]=2;
        animation[4]=Bits(3.5f);animation[6]=1;
        methods[14]=Address(Get);methods[15]=Address(Move);
        parent[42]=c.Target()?current:0;
        parent[43]=U(c.Axis());parent[48]=c.Custom();
        auto range=c.Limits(true);
        std::memcpy(&parent[49],range.data(),16);
        parent[53]=Address(Custom);
    }
    ~Original() { Call(0xb25d70,{table}); }
    void Install() { Call(0xb0ebf0);Check(Word(table+8)==9); }
    Bounds GetRange() {
        Bounds out{};
        Check(Call(0xb23fb0,{owner,0,0,0,P(&out)})==P(&out));
        return out;
    }
    bool Invoke(const char* name,const char* arg) {
        U event[15]{1+c.i%20};event[6]=c.Key();
        return Call(0xb27300,{0,0,P(name),0,0,P(arg)},{P(control),P(event)})&255;
    }
    void State() {
        Dump(animation[2],animation[4],animation[6],int(button[2]),int(button[4]),button[30]&1);
    }
};
} // namespace scenebuiltin
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    spatial32::Prepare();
    bvser32::Redirect();
    HookJump(0x50fd20,reinterpret_cast<void*>(scenebuiltin::System));
    HookJump(0x511c40,reinterpret_cast<void*>(scenebuiltin::Lookup));
    HookJump(0x5127a0,reinterpret_cast<void*>(scenebuiltin::Start));
    HookJump(0x421000,reinterpret_cast<void*>(scenebuiltin::Execute));
    return scenebuiltin::Run<scenebuiltin::Original>(argc,argv);
}