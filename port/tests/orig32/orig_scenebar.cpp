#include "scene_stack.h"
#include "../scenebar_fixture.h"

namespace scenebar {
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
static U current;
static int Capture() { auto owner=Word(0x18f2568);return owner==current?1:owner?2:0; }
bool __thiscall Dispatch(U item,U* event) {
    Check(item==current);
    return Action(event[0],Word(item+0xa4),scenestack::Byte(item+0xb0),Capture());
}
void Prepare() {
    scenestack::Prepare();
    Word(0x18f9760)=P(ops);
    ops[6]=Address(Width);ops[7]=Address(Height);ops[14]=Address(Resources);
    pool=P(methods);
    methods[10]=Address(LoadTexture);
    vt[5]=Address(GetTexture);
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0xb11cf0,reinterpret_cast<void*>(Dispatch));
    Call(0x108ee50);
}
struct Original {
    U scene[17]{},definition[34]{},item[59]{};
    std::array<U,7> bounds=config.Bounds();
    U Id() const { return P(item); }
    U& At(U offset) { return item[offset/4]; }
    U Method(U slot) const { return Word(item[0]+4*slot); }
    Original() {
        current=Id();
        definition[4]=P(bounds.data());definition[5]=P("fixture");definition[6]=P("");
        definition[7]=9;definition[8]=1;
        definition[27]=Bits(config.Opacity());definition[28]=P(config.Name());
        definition[29]=U(config.Direction());definition[30]=config.Adjust();
        definition[31]=Bits(config.Degrees());definition[32]=config.Color();definition[33]=config.Interactive();
        Check(Call(0xb24af0,{P(scene),0,0,0,Id(),P(definition)})==Id());
        Check(At(0)==0x13a551c && At(0x80)==Bits(1) && At(0x84)==1 && !At(0x88));
        Check(At(0xa4)==Bits(1) && At(0xa8)==Bits(10) && At(0xac)==~0u);
        Word(0x18f2568)=config.OtherCapture()?P(scene):0;
        Call(0xb25990,{U(config.Queued())});
        Call(Method(1),{0,Id()});
        Call(Method(6),{0,Id()},{1280,720});
        Call(Method(2),{0,Id()},{Bits(config.Elapsed())});
    }
    ~Original() {
        Word(0x18f2568)=0;
        Call(Method(0),{0,Id()},{0});
        Call(0xb281c0);
        for (auto& s:sheets) Check(s.owner[1]==1 && s.owner[2]==1);
    }
    void Finish() { Call(0xb27da0); }
    void Refresh() { Call(Method(4),{0,Id()}); }
    void Change() {
        Call(0xb24a50,{Id(),0,0,0,0,0,Bits(.625f)});
        Call(0xb24a70,{Id(),config.i%4});
        Call(0xb24a90,{Id(),U(!config.Adjust())});
        Call(0xb24ac0,{Id(),0,0,0,0,0,Bits(9.5f)});
        Call(0xb24ae0,{Id(),~config.Color()});
    }
    bool Event(U type,U key,float x,float y) {
        U event[15]{type,0,Bits(x),Bits(y)};
        event[6]=key;event[14]=14;
        return (Call(Method(5),{0,Id()},{P(event)})&255)!=0;
    }
    void Report() {
        State(At(0x9c)?Word(At(0x9c)+4):0,CallSSE(0xb24a40,{Id()}),Call(0xb24ad0,{Id()}),
              CallSSE(0xb24ab0,{Id()}),int(Call(0xb24a60,{Id()})),int(Call(0xb24a80,{Id()})&255),
              CallSSE(0xb24aa0,{Id()}),(Word(0x18f257c)-Word(0x18f2578))/28,Word(0x18f258c));
    }
};
} // namespace scenebar
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    scenebar::Prepare();
    int result=scenebar::Run<scenebar::Original>(argc,argv);
    Call(0x10bee50);
    return result;
}