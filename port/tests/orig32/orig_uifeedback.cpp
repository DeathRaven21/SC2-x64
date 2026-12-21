#include "animcontrol.h"
#include "script_state.h"
#include "console.h"
#include "../uifeedback_fixture.h"

namespace uifeedback {
using scm32::Word;
using Text=stats32::Text;

// No window or device. The offline scene accepts projected models and
// keeps their transform and first pose until this fixture releases them.
struct Model {
    U data[60]{};
    U tick=0,scale=0,texture=0;
    U xyz[3]{};
    void Move(U start,U end) {
        Check(start==end && Word(start)==Bits(1.f));
        std::memcpy(xyz,reinterpret_cast<void*>(start+16),sizeof xyz);
    }
    ~Model() { if (data[0xe0/4]) Call(0x61b4a0,{P(data+0xe0/4)}); }
};

struct Original {
    static inline Original* test=nullptr;
    static inline Model* current=nullptr;
    static U __cdecl Renderer() { return 1; }
    static void __thiscall Destroy(U* self,U flag) {
        Check(flag==1);
        Expired(self[1]);
    }
    static U New(U tick,U scale,U animate,U texture) {
        U id=Word(0x18f9550);
        Check(id>=1 && id<=5);
        auto& m=test->models[id-1];
        current=&m;
        static U vt=P(reinterpret_cast<void*>(Destroy));
        m.data[0]=P(&vt);
        m.data[1]=id;
        m.data[0xc8/4]=animate<<24;
        m.tick=tick;
        m.scale=Word(scale);
        m.texture=texture;
        Check(Word(scale+4)==m.scale && Word(scale+8)==m.scale);
        return P(m.data);
    }
    static U __thiscall FindProp(U,const Text* id) {
        Check(!std::strcmp(id->c_str(),"prop"));
        return P(test->prop);
    }
    static U __thiscall FindMesh(U,U id) {
        Check(id==P(test->prop)+0x198);
        return 7;
    }
    static U __stdcall Blueprint(U,U tick,U team,U secondary,U mesh,U scale,U animate,U,U) {
        Check(mesh==7 && team==~0u && secondary==~0u);
        return New(tick,scale,animate,0);
    }
    static U __cdecl Mesh(U out,const char* path,U watcher) {
        Check(!watcher && !std::strcmp(path,"unit.scm"));
        Word(out)=test->mesh.mesh;
        Word(out+4)=0;
        return out;
    }
    static U __cdecl Texture(U out,const Text* path,const Text*) {
        Check(!std::strcmp(path->c_str(),"image.dds"));
        Word(out)=99;
        Word(out+4)=0;
        return out;
    }
    static U __stdcall Raw(U,U tick,U side,U scale,U,U,U mesh,U,U texture,U) {
        Check(side==~0u && mesh==test->mesh.mesh && texture==99);
        return New(tick,scale,0,1);
    }
    static void __stdcall Place(U start,U end) { current->Move(start,end); }
    static U __stdcall First(U,U out) {
        Word(out)=test->mesh.mesh;
        Word(out+4)=P(test->mesh.handle.control);
        ++test->mesh.handle.control->strong;
        return out;
    }
    static U __cdecl Clip(U out,const char* path) {
        Check(!std::strcmp(path,"clip.sca"));
        Word(out)=test->clip.p;
        Word(out+4)=0;
        return out;
    }
    static void __thiscall Poses(U self,U start,U end,U flag,U pose,U owner,U second,U other) {
        Check(flag==1 && pose==second && owner==other && owner);
        current->Move(start,end);
        Word(self+0xe0)=pose;
        Word(self+0xe4)=owner;
        Call(0x429250,{0,other});
    }
    static U __cdecl Sprite(U out,const char* name,U border) {
        Check(!std::strcmp(name,"badge.dds") && border==1);
        Word(out)=1002;Word(out+4)=0;
        return out;
    }
    static U __thiscall Camera(U) { return 27; }
    static void __stdcall Submit(U) { Emit(1000); }
    static void __stdcall Select(U,const char* name) { std::printf("%s,",name); }
    static void __stdcall Transforms(U,U camera) { Check(camera==27);Emit(1001); }
    static void __stdcall SetTexture(U texture) { Emit(Word(texture)); }
    static void __stdcall Quad(U a,U b,U c,U d) {
        for (U vertex:{a,b,c,d})
            for (U j=0;j<24;j+=4) Emit(Word(vertex+j));
    }
    static void Setup() {
        scm32::Prepare();
        console32::PrepareOutput();
        Call(0x417a30);Call(0x420030);
        Call(0x108b720);
        Call(0x108b740);
        auto* command=console32::FindCommand("ren_CommandFeedbackTechnique");
        Check(command);
        std::printf("%s %s %s\n",command->name,command->help,reinterpret_cast<Text*>(command->value)->c_str());
        for (U fn:{0x1066560,0x108b780,0x108b7b0,0x108b7c0,0x108b7d0}) Call(fn);
        HookJump(0x44e090,reinterpret_cast<void*>(Sprite));
        HookJump(0x43c680,reinterpret_cast<void*>(Submit));
        HookJump(0x43a590,reinterpret_cast<void*>(Select));
        HookJump(0x43a970,reinterpret_cast<void*>(Transforms));
        HookJump(0x43a9d0,reinterpret_cast<void*>(SetTexture));
        HookJump(0x43aff0,reinterpret_cast<void*>(Quad));
        HookJump(0x9e2b20,reinterpret_cast<void*>(Renderer));
        HookJump(0x9e1740,reinterpret_cast<void*>(Blueprint));
        HookJump(0x5d9300,reinterpret_cast<void*>(Mesh));
        HookJump(0x9db490,reinterpret_cast<void*>(Texture));
        HookJump(0x9e1940,reinterpret_cast<void*>(Raw));
        HookJump(0x9e0a90,reinterpret_cast<void*>(Place));
        HookJump(0x9df7c0,reinterpret_cast<void*>(First));
        HookJump(0x5dabf0,reinterpret_cast<void*>(Clip));
        HookJump(0x9e0b90,reinterpret_cast<void*>(Poses));
    }
    static void Done() {
        anim32::Finish();
        Call(0x10bcaf0);
        Call(0x10bcac0);
        Check(!console32::FindCommand("ren_CommandFeedbackTechnique"));
        Call(0x10bca90);
        console32::FinishCommands();
    }
    anim32::Mesh mesh{"unit.scm"};
    anim32::Clip clip{"clip.sca"};
    script32::State ui;
    Model models[5]{};
    U vt[18]{},rules[1]{P(vt)},session[0x478/4]{},prop[0x1b8/4]{};
    explicit Original(U k) {
        test=this;
        Word(0x18f9550)=0;
        console32::ExecuteCommand(k&1?"ren_CommandFeedbackTechnique Custom":"ren_CommandFeedbackTechnique TSelectionBracket");
        Word(0x18ca654)=P(ui.wrapper);
        vt[16]=P(reinterpret_cast<void*>(FindProp));
        vt[17]=P(reinterpret_cast<void*>(FindMesh));
        session[0x30/4]=P(rules);
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        if (ui.Top()) Call(0x426690,{},{ui.Get(),1});
    }
    void Begin(U tick,float scale) {
        Word(0x18ca63c)=P(session);
        session[0x474/4]=tick;
        prop[0x1b4/4]=Bits(scale);
    }
    void Run(const char* source) { Check(!ui.Run(source)); }
    void Step(float dt) { Call(0xa58f60,{},{Bits(dt)}); }
    void Show() {
        Emit(Word(0x18efe34));
        U root=Word(0x18efe30);
        for (U pos=Word(root);pos!=root;pos=Word(pos)) {
            U id=Word(pos+8),scene=Word(pos+0x3c);

            Emit(id);
            Emit(Word(pos+0x24));
            Emit(Word(pos+0x30));
            if (!scene) {
                Emit(Word(pos+0x28));Emit(Word(pos+0x2c));Emit(Word(pos+0x20));
                continue;
            }
            Check(id>=1 && id<=5 && scene==P(models+id-1));
            const auto& m=models[id-1];
            Emit(Word(scene+0x5c));
            Emit(m.tick);Emit(m.scale);Emit(Word(scene+0xc8)>>24);
            for (auto x:m.xyz) Emit(x);
            Emit(m.texture);
            U pose=Word(scene+0xe0);
            Emit(pose!=0);
            if (pose) {
                U first=Word(pose+0x74);
                Check(Word(pose+0x78)==first+24);
                Emit(Word(pose+0x28));Emit(Word(first+4));Emit(Word(first+8));Emit(Word(first+20));
            }
        }
        U funcs[3]{0,0,P(reinterpret_cast<void*>(Camera))},renderer=P(funcs);
        Call(0xa59010,{P(&renderer),P(&renderer)});
        Check(!ui.Top());
    }
    ~Original() {
        Check(!Word(0x18efe34));
        Word(0x18ca63c)=Word(0x18ca654)=0;
        Call(0x10bcb10);Word(0x18efe38)=0;
    }
};
} // namespace uifeedback

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return uifeedback::Cases<uifeedback::Original>(argc,argv);
}
