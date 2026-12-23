#include "script_state.h"
#include "frontend_scene.h"
#include "../strategicscene_fixture.h"

namespace strategicscene {
using frontend32::Word;
using frontend32::Byte;
namespace {
frontend32::Scene front,back;
U world[0x568/4]{},armies[2]{},sides[2]{},vtable[21]{},camera,wrapper;
bool exists;
float distance;
U __cdecl Lua() { return wrapper; }
U __stdcall Open(const char* alias,const char* file) {
    return Load(alias,file)?front.Address():back.Address();
}
void __stdcall Remove(const char* alias) { Close(alias); }
void __fastcall Drop(U,const char* name) { Check(!std::strcmp(name,"SelectClump")); }
void Bind(const char* name,U handler) {
    Check(!std::strcmp(name,"SelectClump") && handler==0xc179d0);
}
void __cdecl Show(U scene) {
    Check(scene==front.Address() || scene==back.Address());
    events+=scene==front.Address()?'V':'S';
}
void __cdecl Hide(U scene) {
    Check(scene==front.Address() || scene==back.Address());
    events+=scene==front.Address()?'H':'X';
}
U __cdecl Camera(const char* key) { Check(!std::strcmp(key,"WorldCamera"));return exists?P(&camera):0; }
float __thiscall Distance(U obj) { Check(obj==P(&camera));events+='D';return distance; }

void Links(bool subscribed) {
    for (U i:{0u,1u}) {
        U head=P(world)+0x10+16*i,entry=0x18f4ef8+16*i;
        Check(Word(head)==(subscribed?entry:head) && Word(head+4)==Word(head));
        Check(Word(entry)==(subscribed?head:entry) && Word(entry+4)==Word(entry));
    }
}
} // namespace
struct Original {
    script32::State vm;
    U definition[6]{},animation[7]{},entry{};
    Original() {
        wrapper=P(vm.wrapper);
        Check(!vm.Run(setup));
        frontend32::registration=Bind;
        HookJump(0xb26ad0,reinterpret_cast<void*>(Open));
        HookJump(0xb26c20,reinterpret_cast<void*>(Remove));
        HookJump(0xb27250,reinterpret_cast<void*>(Drop));
        HookJump(0xac1100,reinterpret_cast<void*>(Lua));
        HookJump(0x9c13a0,reinterpret_cast<void*>(Camera));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Byte(0x18f489c)=0;
        camera=P(vtable);
        vtable[20]=P(reinterpret_cast<void*>(Distance));
        armies[0]=P(sides);armies[1]=P(sides+1);
        world[0x408/4]=P(armies);
        for (U offset:{0x10u,0x20u}) Word(P(world)+offset)=Word(P(world)+offset+4)=P(world)+offset;
        Call(0xa68420);
        Call(0xc14c30);
        Call(0xc14d60);
        Links(false);
    }
    ~Original() {
        Call(0xc14e00);
        Call(0xc14cd0);
        Call(0xa68520);
        Word(0x18ca63c)=0;
    }
    void Begin(Trial t) {
        Check(!vm.Run(t.Init().c_str()));
        Word(0x18ca63c)=P(world);
        world[0x4c0/4]=t.Army();
        front.Reset(t.Visible(true),t.Active(true));
        back.Reset(t.Visible(false),t.Active(false));
        entry=P(animation);
        back.data[6]=P(&entry);
        back.data[7]=P(&entry)+4*t.Animate();
        definition[0]=P("fade_in");definition[1]=8;definition[3]=6;
        Call(0xb0f130,{P(animation),P(definition)},{back.Address()});
        Check(Call(0xc164b0)==0x18f4e10 && !Word(0x18f4e14) && !Word(0x18f4e18) && !Word(0x18f4e1c));
        Check(!Word(0x18f4e28) && Word(0x18f4e24) && !Word(0x18f4e2c) && !Word(0x18f4e3c));
        Check(!Byte(0x18f4e34) && Byte(0x18f4e35) && !Byte(0x18f4e36) && Word(0x18f4e38)==1);
        Word(0x151de3c)=Bits(t.Bound());
        Enable(t.Requested());
        Call(0xc16590);
        Check(!vm.Run("assert(imports==1)") && !vm.Top());
        Check(Word(0x18f4e2c)==front.Address() && Word(0x18f4e30)==back.Address());
        Links(true);
        std::map<std::string,std::string> sounds;
        U n=Word(Word(0x18f4e24));
        for (U i=0;i<Word(0x18f4e28);++i) {
            Check(n && n!=Word(0x18f4e24));
            auto text=[](U p) { return reinterpret_cast<stats32::Text*>(p)->c_str(); };
            sounds[text(n+12)]=text(n+40);
            n=Word(n+8)==Word(0x18f4e24)?Word(n+4):Word(n+8);
        }
        Settings(sounds);
    }
    void Enable(bool state) { Call(0xc179b0,{0,U(state)}); }
    void FrameUpdate(Frame f) {
        Word(0x18ca63c)=f.world?P(world):0;
        world[0x4c0/4]=f.army;
        Byte(P(world)+0x560)=f.hidden;
        Byte(0x18f3b25)=f.blocked;
        Byte(0x151de61)=f.clumping;
        exists=f.camera;
        distance=Trial{trial}.Bound()+f.delta;
        Call(0xc16bc0);
        Word(0x18ca63c)=P(world);
    }
    void Fade(bool show) { Call(0xc178a0,{},{U(show)}); }
    void Step(float seconds) { Call(0xb0f170,{P(animation)},{Bits(seconds)}); }
    void Dump() {
        U army=Word(0x18f4e3c);
        Check(!army || army==armies[0] || army==armies[1]);
        Check(!animation[6] || animation[6]==0xc17a80);
        float elapsed;
        std::memcpy(&elapsed,animation+4,sizeof elapsed);
        State(Byte(0x18f4e34),Byte(0x18f4e35),Byte(0x18f4e36),front.Visible(),back.Visible(),
              Call(0xc17880)&255,army?U(army==armies[1]):~0u,animation[2],int(animation[3]),
              elapsed,animation[6]!=0);
    }
    void End() {
        Call(0xc16980);
        Links(false);
        Check(!Word(0x18f4e2c) && !Word(0x18f4e30) && !vm.Top());
        Call(0xc16540);
        Check(!Word(0x18f4e24) && !Word(0x18f4e28));
        Call(0xb0f160,{P(animation)});
    }
};
} // namespace strategicscene
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    frontend32::Prepare();
    stats32::PrepareValues(true);
    Call(0x1065f10);
    int result;
    {
        strategicscene::Original driver;
        result=strategicscene::Run(driver,argc,argv);
    }
    Call(0x109b920);
    return result;
}
