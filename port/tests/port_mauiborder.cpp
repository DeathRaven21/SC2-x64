#include "mauitextures_native.h"
#include "mauiborder_fixture.h"
#include "../src/moho/MauiBorder.h"
#include "../src/moho/MauiBorderLua.h"
#include "../src/moho/GlyphRenderer.h"
#include "../src/moho/PrimitiveBatch.h"
#include "gpg/Log.h"

namespace mauitest {
using namespace Moho;
struct Recorder final : PrimitiveBatch,IGlyphRenderer {
    void Submit() override { std::abort(); }
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& t) override {
        if (auto* file=dynamic_cast<CD3DFileBatchTexture*>(t.get())) std::printf(" %s",file->Name().c_str());
        else std::printf(" #%08x",dynamic_cast<CD3DSolidBatchTexture&>(*t).Color());
    }
    void DrawQuad(const TextureVertex& a,const TextureVertex& b,
                  const TextureVertex& c,const TextureVertex& d) override {
        for (auto* v:{&a,&b,&c,&d})
            Vertex(v->position.x,v->position.y,v->position.z,v->color,v->texCoord.u,v->texCoord.v);
    }
};
struct Log : gpg::LogTarget {
    Log() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        if (category==1) std::printf(" {%s}",text.c_str());
    }
};
struct Native : maui64::TextureState {
    Native() { MAUI_RegisterBorderMethods(vm.Get(),&cache); }
    void Draw(U n,bool dump) {
        auto& c=dynamic_cast<CMauiBorder&>(*root->mChildren.front());
        Check(c.GetDerivedObjectRef().mObj==&c);
        Check(!std::strcmp(c.GetClass()->GetName(),"CMauiBorder"));
        c.mColor=0x7f908000u+n;
        if (dump) { Log log;c.Dump(); }
        Recorder recorder;
        c.Draw(recorder,1);
        std::printf(" |");
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::Cases<mauitest::Native>(argc,argv); }
