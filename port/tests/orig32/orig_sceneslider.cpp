#include "scene_stack.h"
#include "shape_batch.h"
#include "../sceneslider_fixture.h"

namespace sceneslider {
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
float* __thiscall Size(U,float* result) {
    result[0]=config.ThumbWidth();result[1]=config.ThumbHeight();result[2]=0;
    return result;
}
void Prepare() {
    scenestack::Prepare();
    shapes::InitShapes();
    Word(0x18f9760)=P(ops);
    ops[6]=Address(Width);ops[7]=Address(Height);ops[14]=Address(Resources);
    pool=P(methods);methods[10]=Address(LoadTexture);
    vt[1]=Address(Size);vt[5]=Address(GetTexture);
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0x43ad00,reinterpret_cast<void*>(Bind));
    Call(0x108ee50);
}
struct Original {
    U scene[17]{},definition[35]{},item[44]{};
    std::array<U,7> bounds=config.Bounds();
    U Id() const { return P(item); }
    U& At(U offset) { return item[offset/4]; }
    U Method(U slot) const { return Word(item[0]+4*slot); }
    Original() {
        definition[4]=P(bounds.data());definition[5]=P("fixture");definition[6]=P("");
        definition[7]=9;definition[8]=1;
        for (U i=0;i<4;++i) definition[27+i]=P(config.Tile(i));
        definition[31]=Bits(config.Opacity());definition[32]=U(config.Axis());
        definition[33]=U(config.Step());definition[34]=config.Color();
        Check(Call(0xb24100,{P(scene),0,0,0,Id(),P(definition)})==Id());
        Check(At(0)==0x13a54cc && At(0x90)==1 && !At(0x9c));
        Call(0xb240b0,{Id(),0,0,0,0,0,Bits(.625f)});
        Check(CallSSE(0xb240c0,{Id()})==Bits(.625f));
        Check(Call(0xb240e0,{Id()})==~0u);
        Call(0xb240f0,{Id(),0x12345678});
        Check(Call(0xb240e0,{Id()})==0x12345678);
        Word(0x18f2568)=config.OtherCapture()?P(scene):0;
        Call(0xb25990,{U(config.Queued())});
        Call(Method(1),{0,Id()});
        Call(Method(6),{0,Id()},{1280,720});
        Call(Method(2),{0,Id()},{Bits(config.Elapsed())});
        Call(Method(4),{0,Id()});
    }
    ~Original() {
        Word(0x18f2568)=0;
        Call(Method(0),{0,Id()},{0});
        Call(0xb281c0);
        for (auto& s:sheets) Check(s.owner[1]==1 && s.owner[2]==1);
    }
    void SetState(int value) { Call(0xb24910,{Id(),0,U(value)}); }
    bool Event(U type,U key,float x,float y) {
        U event[15]{type,0,Bits(x),Bits(y)};
        event[6]=key;event[14]=14;
        return (Call(Method(5),{0,Id()},{P(event)})&255)!=0;
    }
    U Index(U offset) { return At(offset)?Word(At(offset)+4):0; }
    void Report() {
        auto capture=Word(0x18f2568);
        State(Index(0x80),Index(0x88),CallSSE(0xb240c0,{Id()}),Call(0xb240e0,{Id()}),
              int(At(0x90)),int(Call(0xb240d0,{Id()})),int(At(0x9c)),int(At(0x98)),
              At(0x94)&255,capture==Id()?1:capture?2:0);
    }
    Box Measure() {
        U r[7]{};
        Check(Call(0xb24930,{0,0,0,0,P(r),Id()})==P(r));
        Box bounds{int(r[0]),int(r[1]),int(r[2]),int(r[3])};
        Limit(bounds,int(Call(0xb249e0,{0,0,0,0,Id()})));
        return bounds;
    }
    void Render() {
        shapes::Session batch;
        Call(Method(3),{0,Id()},{P(&batch)});
        batch.Flush();
    }
};
} // namespace sceneslider
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    sceneslider::Prepare();
    int result=sceneslider::Run<sceneslider::Original>(argc,argv);
    Call(0x10bee50);
    return result;
}