#include "mauitextures_native.h"
#include "mauiselector_fixture.h"
#include "shape_batch.h"
#include "../src/moho/MauiBitmapLua.h"
#include "../src/moho/MauiWheelSelector.h"
#include "../src/moho/MauiWheelSelectorLua.h"
#include "../src/moho/GlyphRenderer.h"
#include "gpg/Log.h"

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
    CMauiWheelSelector* wheel=nullptr;
    Native() {
        MAUI_RegisterBitmapMethods(vm.Get(),&cache);
        MAUI_RegisterWheelSelectorMethods(vm.Get(),&cache);
    }
    void Start() {
        wheel=dynamic_cast<CMauiWheelSelector*>(root->mChildren.front());
        Check(wheel && wheel->GetDerivedObjectRef().mObj==wheel);
        Check(wheel->GetClass()==gpg::RTYPE_Of<CMauiWheelSelector>());
        Check(!std::strcmp(wheel->GetClass()->GetName(),"CMauiWheelSelector"));
    }
    void Read(U i) {
        auto& w=*wheel;
        Trace(w.mAnalogControl,w.mActive,Bits(w.mOffset),Bits(w.mAngle),Bits(w.mDisplayAngle),
              Bits(w.mInputAngle),w.mSelections,w.mSelected,w.mSelection,Bits(w.mElapsed),
              w.mHidden,w.mNeedsFrameUpdate);
        if (i%37==0) { Log log;wheel->Dump(); }
    }
    bool Send(Event e) {
        MauiEvent m;
        m.type=EMauiEventType(e.type);
        m.axis=EMauiJoystickAxis(e.axis);
        m.joystickX=e.x;
        m.joystickY=e.y;
        m.sampleX=e.a;
        m.sampleY=e.b;
        return wheel->HandleEvent(m);
    }
    void Frame(float dt) { wheel->OnFrame(dt); }
    void Hide(bool value) { wheel->SetHidden(value); }
    void Position(U n,U total) {
        auto p=wheel->IconPosition(n,total);
        std::printf(" pos:%08x,%08x",Bits(p.x),Bits(p.y));
    }
    void Draw(U i) {
        wheel->mRotation=i%3?.35f:0;
        wheel->mRotationX=3;
        wheel->mRotationY=-4;
        wheel->Draw(batch,1);
        batch.Flush();
    }
    void End() {
        root->Destroy();
        Check(wheel->mDestroyed);
        owner.Collect();
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::Cases<mauitest::Native>(argc,argv); }
