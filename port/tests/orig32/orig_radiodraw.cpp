#include "scene_stack.h"
#include "shape_batch.h"
#include "../radiodraw_fixture.h"

namespace radiodraw {
using bvser32::Word;
using scenestack::Address;
static U pool,ops[15]{},methods[11]{},vt[6]{};
struct Sheet { U table=0,id=0,owner[3]{0,1,1}; };
static Sheet sheets[64];
U __cdecl Device() { return 0x18f9760; }
U __thiscall Resources(U) { return P(&pool); }
U __thiscall Width(U,U head) { Check(!head);return 1280; }
U __thiscall Height(U,U head) { Check(!head);return 720; }
U* __thiscall LoadTexture(U,U* result,const char* name,U watcher,U fallback) {
    Check(!watcher && !fallback);
    if (Load(name)) {
        Check(serial<64);
        Sheet& sheet=sheets[serial];
        sheet.id=serial;sheet.table=P(vt);
        ++sheet.owner[1];
        result[0]=P(&sheet);result[1]=P(sheet.owner);
    } else result[0]=result[1]=0;
    return result;
}
U* __thiscall GetTexture(U,U* result) {
    Get();result[0]=result[1]=0;
    return result;
}
void __stdcall Bind(U,Sheet* value,U* refs) {
    Draw(value->id);
    Check(refs[1]>1);
    --refs[1];
}
U __thiscall Send(U,U* e) { return Event(true,e[0],e[6],e[2],e[3]); }
U __thiscall Action(U,U* e) { return Event(false,e[0],e[6],e[2],e[3]); }
void Prepare() {
    scenestack::Prepare();
    shapes::InitShapes();
    Word(0x18f9760)=P(ops);
    ops[6]=Address(Width);ops[7]=Address(Height);ops[14]=Address(Resources);
    pool=P(methods);
    methods[10]=Address(LoadTexture);
    vt[5]=Address(GetTexture);
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0x43ad00,reinterpret_cast<void*>(Bind));
    HookJump(0xb11c10,reinterpret_cast<void*>(Send));
    HookJump(0xb11cf0,reinterpret_cast<void*>(Action));
    Call(0x108ee50);
}
struct Original {
    U scene[17]{},definition[39]{},radio[0x1b0/4]{};
    std::array<U,7> bounds=config.Bounds();
    std::array<U,4> uv=config.UV();
    U Id() const { return P(radio); }
    U& At(U offset) { return radio[offset/4]; }
    U Method(U slot) const { return Word(radio[0]+4*slot); }
    Original() {
        definition[4]=P(bounds.data());definition[5]=P("fixture");definition[6]=P("");
        definition[7]=9;definition[8]=1;
        definition[27]=Bits(config.Opacity());
        for (U i=0;i<8;++i) definition[28+i]=P(config.Name(i));
        definition[36]=config.Checked();definition[37]=P(uv.data());definition[38]=config.Color();
        Check(Call(0xb1ecf0,{P(scene),0,0,0,Id(),P(definition)})==Id());
        Check(At(0)==0x13a53cc && At(4)==1 && !At(0x88));
        Check(CallSSE(0xb1ecb0,{Id()})==Bits(1) && Call(0xb1ecd0,{Id()})==~0u);
        Check((Call(0xb1ecc0,{Id()})&255)==1);
        Call(0xb25990,{U(config.Queued())});
        Call(Method(1),{0,Id()});
        Call(Method(6),{0,Id()},{1280,720});
        Call(Method(2),{0,Id()},{Bits(config.Elapsed())});
        U group[33]{},layout[30]{},children[1]{Id()};
        scene[2]=P(children);scene[3]=P(children+1);
        layout[4]=P(bounds.data());layout[5]=P("group");layout[6]=P("");
        layout[7]=101;layout[8]=1;layout[27]=config.i%5;layout[29]=config.i%2?9:42;
        Check(Call(0xb1f830,{P(scene),0,0,0,P(group),P(layout)})==P(group));
        auto slot=[&](unsigned i) { return Word(group[0]+4*i); };
        Call(slot(1),{0,P(group)});
        Call(slot(2),{0,P(group)},{Bits(config.Elapsed())});
        Call(slot(18),{0,P(group)});
        Check(Call(0xb1f820,{P(group)})==config.i%5);
        Check(int(group[32])==(config.i%2?0:-1));
        if (config.i&1) Call(0xb1f880,{0,P(group)});
        else Call(slot(0),{0,P(group)},{0});
        scene[2]=scene[3]=0;
    }
    ~Original() {
        Call(Method(0),{0,Id()},{0});
        Call(0xb281c0);
        for (auto& s:sheets) Check(s.owner[1]==1 && s.owner[2]==1);
    }
    void Finish() { Call(0xb27da0); }
    void Refresh() { Call(Method(4),{0,Id()}); }
    void Select(bool value) { Call(0xb1f4e0,{0,Id()},{U(value),1}); }
    void SetState(int value) { Call(0xb1f7f0,{Id(),0,U(value)}); }
    void Enable() { Call(0xb1f810,{Id(),1}); }
    void Change() {
        scenestack::Byte(Id()+0x79)=config.i%11==3;
        Call(0xb1f810,{Id(),U(!config.Disabled())});
        Call(0xb1ece0,{Id(),config.Color()+42});
        if (config.Pivot()) {
            scenestack::Byte(Id()+0x94)=1;At(0x8c)=Bits(27.75f);At(0x90)=Bits(-.5f);
        }
    }
    bool Event(U type,U key,float x,float y) {
        U event[15]{type,0,Bits(x),Bits(y)};
        event[6]=key;
        event[14]=14;
        return (Call(Method(5),{0,Id()},{P(event)})&255)!=0;
    }
    void Report() {
        auto* path=reinterpret_cast<stats32::Text*>(radio+0xb4/4);
        State(path->c_str(),At(0x84)?Word(At(0x84)+4):0,CallSSE(0xb1ecb0,{Id()}),
              Call(0xb1ecd0,{Id()}),radio+0xa0/4,(Word(0x18f257c)-Word(0x18f2578))/28,Word(0x18f258c));
        std::printf(" skip%u",Call(0xb1eca0,{Id()})&255);
        Data(int(At(0x98)),Call(0xb1ecc0,{Id()})&255,scenestack::Byte(Id()+0x95),scenestack::Byte(Id()+0x9c));
    }
    void Render() {
        shapes::Session batch;
        Call(Method(3),{0,Id()},{P(&batch)});
        batch.Flush();
    }
};
} // namespace radiodraw
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    radiodraw::Prepare();
    int result=radiodraw::Run<radiodraw::Original>(argc,argv);
    Call(0x10bee50);
    return result;
}