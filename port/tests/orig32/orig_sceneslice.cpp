#include "scene_stack.h"
#include "shape_batch.h"
#include "../sceneslice_fixture.h"

namespace sceneslice {
using bvser32::Word;
using scenestack::Address;
static U pool,ops[15]{},resources[11]{},vt[6]{};
struct Sheet { U table=0,id=0,owner[3]{0,1,1}; };
static Sheet sheets[96];

U __cdecl Device() { return 0x18f9760; }
U __thiscall Resources(U) { return P(&pool); }
U __thiscall Width(U,U head) { Check(!head);return 1280; }
U __thiscall Height(U,U head) { Check(!head);return 720; }
U* __thiscall LoadTexture(U,U* result,const char* name,U watcher,U fallback) {
    Check(!watcher && !fallback);
    if (Load(name)) {
        Sheet& sheet=sheets[serial];
        sheet.id=serial;sheet.table=P(vt);
        ++sheet.owner[1];
        result[0]=P(&sheet);result[1]=P(sheet.owner);
    } else result[0]=result[1]=0;
    return result;
}
float* __thiscall GetSize(Sheet* self,float* value) {
    Measure(self->id);
    value[0]=config.Width(self->id);value[1]=config.Height(self->id);value[2]=0;
    return value;
}
U* __thiscall GetTexture(Sheet* self,U* result) {
    Get(self->id);
    result[0]=result[1]=0;
    return result;
}
void __stdcall Bind(U,Sheet* value,U* refs) {
    Draw(value->id);
    Check(refs[1]>1);
    --refs[1];
}
void Prepare() {
    scenestack::Prepare();
    shapes::InitShapes();
    Word(0x18f9760)=P(ops);
    ops[6]=Address(Width);ops[7]=Address(Height);ops[14]=Address(Resources);
    pool=P(resources);resources[10]=Address(LoadTexture);
    vt[1]=Address(GetSize);vt[5]=Address(GetTexture);
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0x43ad00,reinterpret_cast<void*>(Bind));
    Call(0x108ee50);
}

struct Original {
    U scene[17]{},definition[38]{},item[115]{};
    auto Id() const { return P(item); }
    U& At(U offset) { return item[offset/4]; }
    U Method(U slot) const { return Word(item[0]+4*slot); }
    std::array<U,7> bounds=config.Box();
    Paths names=config.Names(0);
    Original() {
        definition[4]=P(bounds.data());definition[5]=P("frame");definition[6]=P("");
        definition[7]=9;definition[8]=1;
        definition[27]=Bits(config.Alpha());
        for (U j=0;j<config.Count();++j) definition[28+j]=P(names[j].c_str());
        definition[28+config.Count()]=config.Color();
        if (config.Nine())
            Check(Call(0xb18f60,{P(scene),0,0,0,Id()},{P(definition)})==Id());
        else Check(Call(0xb18480,{P(scene),0,0,0,Id(),P(definition)})==Id());
        Check(At(0)==(config.Nine()?0x13a5194u:0x13a5144u));
        Check(At(4)==1 && At(0x54)==(config.Nine()?15u:14u) && At(0x84+36*config.Count())==~0u);
        for (U j=0;j<config.Count();++j) Check(!At(0x84+36*j));
        Collect(config.Queued());
        Call(Method(1),{0,Id()});
        Call(Method(6),{0,Id()},{1280,720});
    }
    ~Original() {
        Call(Method(0),{0,Id()},{0});
        Call(0xb281c0);
        for (auto& s:sheets) Check(s.owner[1]==1 && s.owner[2]==1);
    }
    void Collect(bool on) { Call(0xb25990,{U(on)}); }
    void Finish() { Call(0xb27da0); }
    void Refresh() { Call(Method(4),{0,Id()}); }
    void Set(const Paths& paths) {
        auto p=[&](U i){return P(paths[i].c_str());};
        if (config.Nine())
            Call(0xb19c80,{0,0,0,0,Id()},{p(0),p(1),p(2),p(3),p(4),p(5),p(6),p(7),p(8)});
        else Call(0xb189e0,{0,p(0),0,0,Id()},{p(1),p(2)});
    }
    void Report() {
        State(At(0x80),At(0x84+36*config.Count()),(Word(0x18f257c)-Word(0x18f2578))/28,Word(0x18f258c));
        for (U j=0;j<config.Count();++j) {
            U sheet=At(0x84+36*j);
            auto& path=*reinterpret_cast<stats32::Text*>(Id()+0x8c+36*j);
            Value(path.c_str(),sheet?Word(sheet+4):0);
        }
    }
    void Update() {
        Call(Method(2),{0,Id()},{Bits(config.Elapsed())});
        if (config.Nine()) {
            Check(CallSSE(0xb18f30,{Id()})==Bits(config.Alpha()) && Call(0xb18f40,{Id()})==config.Color());
            Call(0xb18f20,{Id(),0,0,0,0,0,Bits(.625f)});
            Call(0xb18f50,{Id(),~config.Color()});
        } else {
            Check(CallSSE(0xb18450,{Id()})==Bits(config.Alpha()) && Call(0xb18460,{Id()})==config.Color());
            Call(0xb18440,{Id(),0,0,0,0,0,Bits(.625f)});
            Call(0xb18470,{Id(),~config.Color()});
        }
    }
    void Render() {
        shapes::Session batch;
        Call(Method(3),{0,Id()},{P(&batch)});
        batch.Flush();
    }
};
} // namespace sceneslice
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    sceneslice::Prepare();
    int result=sceneslice::Run<sceneslice::Original>(argc,argv);
    Call(0x10bee50);
    return result;
}
