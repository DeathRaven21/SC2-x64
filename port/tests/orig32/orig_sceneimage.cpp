#include "scene_stack.h"
#include "shape_batch.h"
#include "../sceneimage_fixture.h"

namespace sceneimage {
using bvser32::Word;
using scenestack::Address;
static U pool,ops[15]{},methods[18]{},vt[9]{};
struct Sheet { U table=0,id=0,owner[3]{0,1,1}; };
static Sheet sheets[16];

U __cdecl Device() { return 0x18f9760; }
U __thiscall Resources(U) { return P(&pool); }
U __thiscall Width(U,U head) { Check(!head);return config.ScreenWidth(); }
U __thiscall Height(U,U head) { Check(!head);return config.ScreenHeight(); }
U* SheetRef(U* value,bool valid) {
    if (valid) {
        Check(serial<16);
        Sheet& sheet=sheets[serial];
        sheet.id=serial;sheet.table=P(vt);
        ++sheet.owner[1];
        value[0]=P(&sheet);value[1]=P(sheet.owner);
    } else value[0]=value[1]=0;
    return value;
}
U* __thiscall LoadTexture(U,U* result,const char* name,U watcher,U fallback) {
    Check(!watcher && !fallback);
    return SheetRef(result,Load(name));
}
U* __thiscall CreateTexture(U,U* result,U w,U h,U format) {
    Create(w,h,format);
    return SheetRef(result,true);
}
float* __thiscall GetSize(U,float* value) {
    Size();value[0]=config.SheetX();value[1]=config.SheetY();value[2]=0;
    return value;
}
U* __thiscall GetTexture(U,U* result) {
    Get();result[0]=result[1]=0;
    return result;
}
bool __thiscall LockPixels(U,U* pitch,void** data) { return Lock(*pitch,*data); }
bool __thiscall UnlockPixels(U) { return Unlock(); }
void __stdcall Bind(U,Sheet* value,U* refs) {
    Draw(value->id);
    Check(refs[1]>1);
    --refs[1];
}
void __stdcall Select(U,const char* name) { Shader(name); }
void __cdecl Surface(U,U) { Custom(); }
void Prepare() {
    scenestack::Prepare();
    shapes::InitShapes();
    Word(0x18f9760)=P(ops);
    ops[6]=Address(Width);ops[7]=Address(Height);ops[14]=Address(Resources);
    pool=P(methods);
    methods[10]=Address(LoadTexture);methods[17]=Address(CreateTexture);
    vt[1]=Address(GetSize);vt[5]=Address(GetTexture);
    vt[6]=Address(LockPixels);vt[8]=Address(UnlockPixels);
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0x43ad00,reinterpret_cast<void*>(Bind));
    HookJump(0x43a590,reinterpret_cast<void*>(Select));
    Call(0x108ee50);
}
struct Original {
    U scene[17]{},definition[32]{},image[57]{};
    std::array<U,7> bounds=config.Bounds();
    std::array<U,4> uv=config.UV();
    U Id() const { return P(image); }
    U& At(U offset) { return image[offset/4]; }
    U Method(U slot) const { return Word(image[0]+4*slot); }
    Original() {
        definition[4]=P(bounds.data());definition[5]=P("fixture");definition[6]=P("");
        definition[7]=9;definition[8]=1;
        definition[27]=Bits(config.Opacity());definition[28]=P(config.Name());
        definition[29]=P(uv.data());definition[30]=config.Color();definition[31]=config.Tiled();
        Check(Call(0xb178c0,{0,P(scene),0,0,Id(),P(definition)})==Id());
        Check(At(0)==0x13a50f4 && At(4)==0 && !At(0xa0));
        Check(CallSSE(0xb17860,{Id()})==Bits(1) && Call(0xb178a0,{Id()})==~0u);
        Check(!At(0xb4) && !At(0xb8) && At(0xbc)==Bits(1) && At(0xc0)==Bits(1));
        Check(!At(0xc8) && !At(0xcc) && !At(0xd0) && !At(0xd4) && !At(0xd8));
        Collect(config.Queued());
        Call(Method(1),{0,Id()});
        Check(!At(4) && At(0x18)==bounds[4] && At(0x1c)==bounds[5]);
        Call(Method(6),{0,Id()},{1024,768});
    }
    ~Original() {
        Call(Method(0),{0,Id()},{0});
        Call(0xb281c0);
        for (auto& s:sheets) Check(s.owner[1]==1 && s.owner[2]==1);
    }
    void Collect(bool on) { Call(0xb25990,{U(on)}); }
    void Finish() { Call(0xb27da0); }
    void Refresh() { Call(Method(4),{0,Id()}); }
    void Set(const char* name) { Call(0xb17f00,{0,0,0,0,0,Id()},{P(name)}); }
    void SetPixels() {
        U refs[]={0,2,1};
        Call(0xb18110,{0,config.Width()},{Id(),config.Height(),0,P(refs),
             P(src.data()),P(src.data()+src.size())});
        Check(refs[1]==1 && refs[2]==1);
    }
    void Report() {
        auto* path=reinterpret_cast<stats32::Text*>(image+0x84/4);
        State(path->c_str(),At(0xa0)?Word(At(0xa0)+4):0,CallSSE(0xb17860,{Id()}),
              Call(0xb178a0,{Id()}),image+0xb4/4,(Word(0x18f257c)-Word(0x18f2578))/28,Word(0x18f258c));
    }
    void Update() {
        At(0xc8)=Bits(config.SpeedX());At(0xcc)=Bits(config.SpeedY());
        At(0xd4)=Bits(config.UVRotation());
        Call(0xb17850,{Id(),0,0,0,0,0,Bits(config.Opacity())});
        Call(0xb178b0,{Id(),config.Color()});
        if (config.Pivot()) {
            At(0xb0)=1;At(0xa8)=Bits(27.75f);At(0xac)=Bits(-.5f);
        }
        if (config.UVPivot()) {
            float pivot[]={.5f,-1.f};
            Call(0xb18420,{Id(),P(pivot)});
        }
        At(0x74)=config.Custom()?Address(Surface):0;
        Call(Method(2),{0,Id()},{Bits(config.Elapsed())});
    }
    void Render() {
        shapes::Session batch;
        Call(Method(3),{0,Id()},{P(&batch)});
        batch.Flush();
    }
};
} // namespace sceneimage
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    sceneimage::Prepare();
    int result=sceneimage::Run<sceneimage::Original>(argc,argv);
    Call(0x10bee50);
    return result;
}