#include "mauitextures_native.h"
#include "mauibackdrop_fixture.h"
#include "shape_batch.h"
#include "../src/moho/MauiBitmapLua.h"
#include "../src/moho/MauiWheelBackdrop.h"
#include "../src/moho/MauiWheelBackdropLua.h"
#include "../src/moho/GlyphRenderer.h"
#include "gpg/Log.h"

void PLAT_QueryPerformanceCounter(std::int64_t* out) { *out=mauitest::now; }
void PLAT_QueryPerformanceFrequency(std::int64_t* out) { *out=mauitest::frequency; }

namespace mauitest {
using namespace Moho;
struct Batch : shapes::Session,IGlyphRenderer {
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& texture) override {
        Check(bool(texture));
        Bound(texture->width,texture->height);
    }
    void DrawQuad(const TextureVertex& a,const TextureVertex& b,
                  const TextureVertex& c,const TextureVertex& d) override {
        PrimitiveBatch::DrawQuad(a,b,c,d);
    }
};
struct Log : gpg::LogTarget {
    Log() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        if (category==1) std::printf(" {%s}",text.c_str());
    }
};
struct Native : maui64::TextureState {
    Batch batch;
    CMauiWheelBackdrop* wheel=nullptr;
    Native() {
        MAUI_RegisterBitmapMethods(vm.Get(),&cache);
        MAUI_RegisterWheelBackdropMethods(vm.Get());
    }
    void Start() {
        wheel=dynamic_cast<CMauiWheelBackdrop*>(root->mChildren.front());
        Check(wheel && wheel->GetDerivedObjectRef().mObj==wheel);
        Check(wheel->GetClass()==gpg::RTYPE_Of<CMauiWheelBackdrop>());
        Check(!std::strcmp(wheel->GetClass()->GetName(),"CMauiWheelBackdrop"));
    }
    void Read(U i) {
        Trace(Bits(wheel->mInnerThickness),Bits(wheel->mOuterThickness),wheel->mSegments,
              Bits(wheel->mCreated),Bits(wheel->mHoldTimeout));
        if (i%37==0) { Log log;wheel->Dump(); }
    }
    void Draw() { wheel->Draw(batch,1);batch.Flush(); }
    void End() {
        root->Destroy();
        Check(wheel->mDestroyed);
        owner.Collect();
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::Cases<mauitest::Native>(argc,argv); }
