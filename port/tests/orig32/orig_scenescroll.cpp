#include "scene_stack.h"
#include "../scenescroll_fixture.h"

namespace scenescroll {
using bvser32::Word;
using scenestack::Address;
static U pool,ops[15]{},methods[11]{},vt[6]{};
struct Sheet { U table=0,id=0,owner[3]{0,1,1}; };
static Sheet sheets[96];
U __cdecl Device() { return 0x18f9760; }
U __thiscall Resources(U) { return P(&pool); }
U __thiscall Width(U,U head) { Check(!head);return 1280; }
U __thiscall Height(U,U head) { Check(!head);return 720; }
U* __thiscall LoadTexture(U,U* result,const char* name,U watcher,U fallback) {
    Check(!watcher && !fallback);
    if (Load(name)) {
        Check(serial<96);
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
U currentId;
void __stdcall Bind(U,Sheet* value,U* refs) {
    currentId=value->id;
    Draw(value->id);
    Check(refs[1]>1);
    --refs[1];
}
float* __thiscall Size(Sheet* sheet,float* result) {
    result[0]=13;result[1]=config.Cap(sheet->id);result[2]=0;
    return result;
}
void __stdcall Rect(U* a,U* b,U* c,U* d) { editdraw::Quad(currentId,a,b,c,d); }

Range* __thiscall Values(U,Range* out,int axis) {
    *out=Query(axis);
    return out;
}
void __thiscall Lines(U,int axis,float v) { Move('l',axis,v); }
void __thiscall Pages(U,int axis,float v) { Move('p',axis,v); }
void __thiscall Position(U,int axis,float v) { Move('a',axis,v); }
void __cdecl CustomLines(U,int axis,float v) { Move('L',axis,v); }
void __cdecl CustomPages(U,int axis,float v) { Move('P',axis,v); }
void __cdecl CustomPosition(U,int axis,float v) { Move('A',axis,v); }

void Prepare() {
    scenestack::Prepare();
    Word(0x18f9760)=P(ops);
    ops[6]=Address(Width);ops[7]=Address(Height);ops[14]=Address(Resources);
    pool=P(methods);
    methods[10]=Address(LoadTexture);
    vt[1]=Address(Size);
    vt[5]=Address(GetTexture);
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0x43ad00,reinterpret_cast<void*>(Bind));
    HookJump(0x43aff0,reinterpret_cast<void*>(Rect));
    Call(0x108ee50);
}
struct Original {
    U scene[17]{},definition[41]{},widget[56]{};
    U ops[18]{},target[31]{P(ops)},description[27]{},layers[1]{P(target)};
    std::array<U,7> bounds=config.Bounds();
    U Id() const { return P(widget); }
    U& At(U offset) { return widget[offset/4]; }
    U Method(U slot) const { return Word(widget[0]+4*slot); }
    Original() {
        ops[14]=Address(Values);
        ops[15]=Address(Lines);ops[16]=Address(Pages);ops[17]=Address(Position);
        target[18]=P(description);description[7]=config.Target()?42:41;
        scene[2]=P(layers);scene[3]=P(layers+1);
        definition[4]=P(bounds.data());definition[5]=P("fixture");definition[6]=P("");
        definition[7]=9;definition[8]=1;
        definition[27]=42;definition[28]=P(config.Tile(0));definition[29]=Bits(config.Opacity());
        for (U i=0;i<9;++i) definition[31+i]=P(config.Tile(i+1));
        definition[40]=config.Color();
        Check(Call(0xb227d0,{P(scene),0,0,0,Id(),P(definition)})==Id());
        Check(At(0)==0x13a547c && At(4)==1 && !At(0xa0) && !At(0xc0) && At(0xbc)==~0u);
        Check(!Call(0xb227a0,{Id()}) && Call(0xb227b0,{Id()})==~0u);
        Call(0xb22780,{Id(),0,0,0,0,0,Bits(.625f)});
        Call(0xb227c0,{Id(),0x10203040});
        Check(CallSSE(0xb22790,{Id()})==Bits(.625f) && Call(0xb227b0,{Id()})==0x10203040);
        Word(0x18f2568)=config.OtherCapture()?P(target):0;
        Call(0xb25990,{U(config.Queued())});
        Call(Method(1),{0,Id()});
        Call(Method(6),{0,Id()},{1280,720});
        Call(Method(2),{0,Id()},{Bits(config.Elapsed())});
        Check(At(0xa8)==(config.Target()?P(target):0));
        At(0xac)=config.Axis();At(0xc0)=config.Custom();
        auto limits=config.Limits();
        std::memcpy(widget+49,limits.data(),16);
        At(0xd4)=Address(CustomLines);At(0xd8)=config.Page()?Address(CustomPages):0;
        At(0xdc)=Address(CustomPosition);
        float a=float(int(At(config.Axis()?12:16))),b=float(int(At(config.Axis()?8:20)));
        if (limits[0]<limits[1]) {
            float first=0,last=0;
            Call(0xb24040,{0,P(&b),P(&a)},{P(limits.data()),P(&first),P(&last)});
            std::printf(" scale %08x.%08x",Bits(first),Bits(last));
        }
    }
    ~Original() {
        Word(0x18f2568)=0;
        Call(Method(0),{0,Id()},{0});
        Call(0xb281c0);
        for (auto& s:sheets) Check(s.owner[1]==1 && s.owner[2]==1);
    }
    void Finish() { Call(0xb27da0); }
    void Refresh() { Call(Method(4),{0,Id()}); }
    void SetState(int value) { Call(0xb23f90,{Id(),0,U(value)}); }
    bool Event(U type,U key,float x,float y,int wheel) {
        U event[15]{type,0,Bits(x),Bits(y),U(wheel)};
        event[6]=key;
        event[14]=14;
        return (Call(Method(5),{0,Id()},{P(event)})&255)!=0;
    }
    U Index(U offset) { return At(offset)?Word(At(offset)+4):0; }
    void Report() {
        auto capture=Word(0x18f2568);
        State(Index(0x80),Index(0x88),Index(0x90),Index(0x98),At(0xa4),At(0xbc),
              (Word(0x18f257c)-Word(0x18f2578))/28,Word(0x18f258c),At(0xa8)!=0,
              int(At(0xa0)),At(0xb0),At(0xb4),At(0xb8)&255,capture==Id()?1:capture?2:0);
    }
    void Render() { Call(Method(3),{0,Id()},{1234}); }
};
} // namespace scenescroll
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    scenescroll::Prepare();
    int result=scenescroll::Run<scenescroll::Original>(argc,argv);
    Call(0x10bee50);
    return result;
}