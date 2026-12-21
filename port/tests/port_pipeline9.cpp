#include "pipeline9_fixture.h"
#include <memory>

static std::unique_ptr<PipelineStateD3D9> state;
static void Start() {
    state=std::make_unique<PipelineStateD3D9>(&driver);
    manager=state->StateManager();
}
static void Finish() {
    manager->lpVtbl->AddRef(manager);
    state.reset();
    Check(manager->lpVtbl->Release(manager)==0);
}
static void Invalidate() { state->Invalidate(); }
static void Defaults() { state->Defaults(); }
static void ClearTextures() { state->ClearTextures(); }
static void ClearTexture(U i) { state->ClearTexture(i); }
static void SetWireframe(bool on) { state->SetWireframe(on); }
static void SetColorWrite(bool rgb,bool a) { state->SetColorWrite(rgb,a); }
static void SetFog(bool on,const D3DMATRIX* m,float x,float y,U c) { state->SetFog(on,m,x,y,c); }
static void SetClipPlane(U i,bool on,const D3DXVECTOR3* a,const D3DXVECTOR3* b,const D3DXMATRIX* m) {
    state->SetClipPlane(i,on,a,b,m);
}
static void Technique() { state->BeforeTechnique(); state->AfterTechnique(); }
#include "pipeline9_script.inc"

int main(int argc,char** argv) {
    return Run(argc>1 ? std::atoi(argv[1]) : 100);
}
