#include "frontend_scene.h"
#include "../sceneradio_fixture.h"

namespace sceneradio {
using frontend32::Word;
using frontend32::Byte;
extern "C" __attribute__((used)) void __cdecl RadioTexture(U item,U texture) {
    Texture(Word(item+0x50),texture-0x100);
}
static __attribute__((naked)) void RefreshTexture() {
    asm volatile("pushl %edi;pushl 8(%esp);call _RadioTexture;addl $8,%esp;ret $4");
}
static U __fastcall Event(U item,U,U* e) { return Send(Word(item+0x50),e[0],e[6],e[2],e[3]); }
static U __fastcall Actions(U item,U,U* e) { return Action(Word(item+0x50),e[0]); }
struct Original {
    frontend32::Control items[limit+1];
    U children[limit]{},defs[limit+1][39]{};
    U parent=items[group].Address();
    Original() {
        HookJump(0xb1f380,reinterpret_cast<void*>(RefreshTexture));
        HookJump(0xb11c10,reinterpret_cast<void*>(Event));
        HookJump(0xb11cf0,reinterpret_cast<void*>(Actions));
        for (U i=0;i<=limit;++i) {
            auto p=items[i].Address();
            Word(p+0x54)=i==group?5:9;
            Word(p+0x50)=i;
            Word(p+0x48)=Word(p+0x7c)=P(defs[i]);
            if (i==group) break;
            children[i]=p;
            Word(p+0x40)=parent;
            for (int k=0;k<8;++k) defs[i][28+k]=0x100+k;
        }
    }
    void Start() {
        Word(parent+0x28)=P(children);
        Word(parent+0x2c)=P(children+trial.Count());
        Word(parent+0x80)=U(trial.Initial());
        defs[group][27]=trial.Axis();
        defs[group][28]=trial.Animate();
        for (U i=0;i<trial.Count();++i) {
            const auto p=children[i];
            defs[i][23]=trial.Index(i);
            Byte(p+0x9d)=trial.Enabled(i);
            Byte(p+0x78)=trial.Visible(i);
            Byte(p+0x79)=trial.Skip(i);
            Byte(p+0x95)=trial.Checked(i);
            Word(p+0x98)=U(trial.State(i));
            Byte(p+0x9c)=trial.Pressed(i);
            auto pos=trial.Geometry(i);
            std::memcpy(items[i].data+2,pos.data(),28);
        }
    }
    bool InputEvent(U i,Input in) {
        U e[15]{U(in.type),0,Bits(in.x),Bits(in.y)};
        e[6]=U(in.key);e[10]=U(in.axis);
        e[11]=(U(in.dx)&0xffff)|(U(in.dy)<<16);
        e[14]=14;
        auto r=Call(i==group?0xb1f910:0xb1f690,{0,items[i].Address()},{P(e)})&255;
        Check(r<2);
        return r!=0;
    }
    void Refresh(U i) { Call(0xb1f680,{0,children[i]}); }
    void Select(U i,bool notify) { Call(0xb1f4e0,{0,children[i]},{1,U(notify)}); }
    void Step(bool next) { Call(next?0xb1fa40:0xb1f9e0,{0,0,0,0,parent}); }
    void Enable(bool yes) { Call(0xb1faf0,{0,0,0,0,0,parent},{U(yes)}); }
    void Reset() { Call(0xb1fb20,{0,0,0,0,0,parent}); }
    void Dump() {
        U current=Call(0xb1fb50,{0,parent});
        Check(current==Call(0xb1fb80,{0,parent,Word(parent+0x80)}));
        DumpGroup(int(Word(parent+0x80)),current?int(Word(current+0x50)):-1,int(Call(0xb1fac0,{0,0,parent})));
        for (U i=0;i<trial.Count();++i) {
            U p=children[i];
            std::array<U,7> pos{};
            std::memcpy(pos.data(),items[i].data+2,28);
            DumpItem(i,int(Word(p+0x98)),Byte(p+0x9c),Byte(p+0x95),Byte(p+0x9d),pos);
        }
    }
};
} // namespace sceneradio
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return sceneradio::Run<sceneradio::Original>(argc,argv);
}
