#include "effectd3d_fixture.h"
#include "../src/plat/EffectStore9.h"
#include "gpg/TextureD3D.h"
#include "gpg/RenderTargets.h"
using namespace fx;
using namespace gpg::gal;

struct Hooks : EffectDeviceHooks {
    void BeforeTechnique() override { Emit('['); }
    void AfterTechnique() override { Emit(']'); }
    void BeforeTexture() override { Emit('T'); }
    ID3DXEffectStateManager* StateManager9() override { Emit('H'); return &manager; }
};
static auto hooks = std::make_shared<Hooks>();
template<class T> static ULONG STDMETHODCALLTYPE Drop(T*) { return 0; }
static void SetupDevice() {
    static IDirect3DBaseTexture9Vtbl t{};
    t.Release=Drop;
    tex9.lpVtbl=&t;
    static IDirect3DSurface9Vtbl s{};
    static IDirect3DSurface9 surface{&s};
    s.Release=Drop;
    s.GetDesc=[](IDirect3DSurface9*,D3DSURFACE_DESC* d) { *d={}; return S_OK; };
    static IDirect3DTexture9Vtbl r{};
    r.Release=Drop;
    r.GetSurfaceLevel=[](IDirect3DTexture9*,UINT,IDirect3DSurface9** out) {
        *out=&surface; return S_OK;
    };
    render9.lpVtbl=&r;
    static IDirect3DCubeTexture9Vtbl c{};
    c.Release=Drop;
    c.GetCubeMapSurface=[](IDirect3DCubeTexture9*,D3DCUBEMAP_FACES,UINT,IDirect3DSurface9** out) {
        *out=&surface; return S_OK;
    };
    cube9.lpVtbl=&c;
    static ID3D10Texture2DVtbl t10{};
    t10.Release=Drop;
    t10.GetDesc=[](ID3D10Texture2D*,D3D10_TEXTURE2D_DESC* d) { *d={}; };
    tex10.lpVtbl=&t10;
    static ID3D10ShaderResourceViewVtbl v{};
    v.Release=Drop;
    texView.lpVtbl=targetView.lpVtbl=&v;
}

static void Dump(const Effect& e) {
    auto& c=e.GetContext();
    auto& b=c.bytes;
    effectctx::Context(c.source,c.flag,c.name.c_str(),c.compiledPath.c_str(),
                       b.mData.get(),b.mBegin,b.mEnd,b.mData.use_count(),bool(c.pool),unsigned(c.macros.size()));
    for (const auto& m : c.macros) effectctx::Pair(m.name.c_str(),m.definition.c_str());
    std::puts("");
}
// Native-only checks for cases where the original dereferences a null
// effect. A driver call here also changes the differential transcript.
static void Detached(EffectTechnique& t, EffectVariable& v) {
    int i=17;
    Check(t.Begin()==0 && !t.Active());
    t.BeginPass(0);
    t.EndPass();
    t.CommitChanges();
    t.End();
    Check(!t.GetAnnotation(i,"absent") && i==17);
    Check(v.Bytes()==0);
    v.SetFloat(1);
    v.SetBool(false);
    v.SetValue(values,sizeof values);
    Check(!v.GetAnnotation(i,"absent") && i==17);
}

static void Empty(Effect& e) {
    e.OnLostDevice();
    e.OnResetDevice();
    Effect::Techniques all;
    e.GetTechniques(all);
    Check(all.empty() && !e.GetVariable("x") && !e.GetTechnique("y"));
}

static void Defaults() {
    EffectD3D9 a;
    EffectD3D10 b;
    Check(!a.Native() && !b.Native());
    Empty(a);
    Empty(b);
    // 0x99ad50 uses the throwing shared-from-this path when creating
    // a D3D9 child with no shared owner.
    ID3DXEffectVtbl table{};
    table.GetTechniqueByName=[](ID3DXEffect*,const char*) { return names[0]; };
    table.Release=Drop;
    ID3DXEffect unmanaged{&table};
    EffectD3D9 standalone({},&unmanaged);
    try { standalone.GetTechnique("test"); std::abort(); }
    catch (const std::bad_weak_ptr&) {}
    Dump(a);
    Dump(b);
}

template<class T> static void Annotations(T& obj, const std::string& name) {
    bool b=true;
    int i=-1;
    float f=-1;
    std::string s="original";
    Scalar('b',obj.GetAnnotation(b,name)); Scalar('B',b);
    Scalar('i',obj.GetAnnotation(i,name)); Scalar('I',i);
    Scalar('f',obj.GetAnnotation(f,name)); Scalar('F',floats::Bits(f));
    Scalar('s',obj.GetAnnotation(s,name)); std::printf("(%s)",s.c_str());
}
static void Technique(EffectTechnique& t, const char* k) {
    std::printf("(%s)",t.GetName().c_str());
    Check(!t.Active());
    Scalar('b',t.Begin());
    Check(t.Active());
    t.BeginPass(index);
    t.CommitChanges();
    t.EndPass();
    t.End();
    Check(!t.Active());
    Annotations(t,k);
}

static void Variable(EffectVariable& v, const char* k, bool ten) {
    std::printf("(%s)",v.GetName().c_str());
    v.SetFlag(uint8_t(index));
    Scalar('x',v.Flag());
    Scalar('z',v.Bytes());
    v.SetBool(trial&1);
    v.SetInt(number);
    v.SetFloat(value);
    v.SetVector(values);
    v.SetMatrix(values);
    v.SetFloatArray(count,values);
    v.SetVectorArray(count,values);
    v.SetMatrixArray(count,values);
    v.SetValue(values,bytes%sizeof values);
    v.SetTexture(nullptr);
    v.SetRenderTarget(nullptr);
    v.SetCubeRenderTarget(nullptr);
    {
        TextureContext c;
        c.type=trial%5;
        if (ten) {
            v.SetTexture(std::make_shared<TextureD3D10>(nullptr,c,&tex10,&texView));
            v.SetRenderTarget(std::make_shared<RenderTargetD3D10>(RenderTargetContext{},nullptr,nullptr,&targetView));
            v.SetCubeRenderTarget(std::make_shared<CubeRenderTargetD3D10>());
        } else {
            v.SetTexture(std::make_shared<TextureD3D9>(nullptr,nullptr,c,&tex9));
            v.SetRenderTarget(std::make_shared<RenderTargetD3D9>(nullptr,RenderTargetContext{},&render9));
            v.SetCubeRenderTarget(std::make_shared<CubeRenderTargetD3D9>(CubeRenderTargetContext{},&cube9));
        }
    }
    Annotations(v,k);
}
static void EffectCase(const effectctx::Sample& s, bool ten) {
    auto c=EffectContext(s.flag,s.name,s.path,gpg::CopyMemBuffer(s.data,s.length),{},nullptr);
    c.AddMacro(s.path,s.name);
    std::shared_ptr<Effect> e;
    if (ten) e=std::make_shared<EffectD3D10>(c,&effect10,hooks);
    else e=std::make_shared<EffectD3D9>(c,&effect9,hooks);
    Dump(*e);
    Scalar('o',U(c.bytes.mData.use_count()));
    e->OnLostDevice();
    e->OnResetDevice();
    auto t=e->GetTechnique(s.name);
    Technique(*t,s.path);
    auto v=e->GetVariable(s.path);
    Variable(*v,s.name,ten);
    Effect::Techniques all;
    e->GetTechniques(all);
    e->GetTechniques(all);
    Scalar('n',U(all.size()));
    for (auto& item : all) std::printf("(%s)",item->GetName().c_str());
    if (!all.empty()) Technique(*all.back(),s.name);
    while (!all.empty()) all.pop_back();
    Check(e.use_count()==1);
    if (trial&1) {
        if (ten) static_cast<EffectD3D10&>(*e).Reset();
        else static_cast<EffectD3D9&>(*e).Reset();
        Dump(*e);
        Empty(*e);
        if (!ten) Detached(*t,*v);
    }
    e.reset();
    if (ten) {
        Technique(*t,s.name);
        v->SetFloat(value);
    } else {
        Detached(*t,*v);
    }
    v.reset();
    t.reset();
}
static void PoolCase(const effectctx::Sample& s) {
    auto p=std::make_shared<EffectPoolD3D9>(s.name,&pool,hooks);
    std::printf("(%s)",p->GetName().c_str());
    Check(p->Native()==&pool);
    p->Reset(s.path,&pool);
    std::printf("(%s)",p->GetName().c_str());
    auto v=p->GetVariable(s.name);
    Variable(*v,s.path,false);
    // The pool's annotation lookup always returns null. Exercise the
    // otherwise unreachable getter slots directly.
    {
        PoolVariableStore store(p);
        D3DXPARAMETER_DESC d{};
        d.Bytes=bytes;
        U marker=index;
        store.GetValue(nullptr,&marker);
        store.GetDesc(nullptr,&d);
        Scalar('g',marker);
        Scalar('d',d.Bytes);
        Scalar('b',store.GetBool(nullptr));
        Scalar('i',store.GetInt(nullptr));
        Scalar('f',floats::Bits(store.GetFloat(nullptr)));
    }
    Check(p.use_count()==1);
    if (trial&1) p->Reset();
    p.reset();
    v->SetBool(true);
    Scalar('Z',v->Bytes());
}

#include "effectd3d_script.inc"
int main(int argc, char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 4096); }
