#include "maui_textures.h"
#include "shape_batch.h"
#include "../uimappreview_fixture.h"

namespace mauitest {
using namespace maui32;
struct Original : TextureState {
    static inline U sample,vt[2]{},sheet,refs[3]{},ops[3]{};
    U device[15]{},resources[11]{},resource=P(resources);
    static U __thiscall DeviceResources(U) { return active; }
    static inline U active;
    static void __thiscall Dispose(U self) {
        Check(self==P(refs) && !refs[1]);
        std::printf(" R");
    }
    static void __thiscall DeleteRef(U self) { Check(self==P(refs) && !refs[1] && !refs[2]); }
    static U __thiscall Texture(U,U* out,const char* name,U watcher,U fallback) {
        Check(!watcher && (fallback&255) && !refs[1] && !refs[2]);
        out[0]=out[1]=0;
        if (Load(name)) {
            refs[1]=refs[2]=1;
            out[0]=P(&sheet);
            out[1]=P(refs);
        }
        return P(out);
    }
    static U __thiscall Dimensions(U self,float* out) {
        Check(self==P(&sheet));
        Size(sample,out[0],out[1]);
        out[2]=0;
        return P(out);
    }
    static void __stdcall BindSheet(U,U address,U shared) {
        Check(address==P(&sheet) && shared==P(refs) && refs[1]==2);
        Call(0x429250,{0,shared});
    }
    explicit Original(U n) {
        sample=n;
        device[14]=P(reinterpret_cast<void*>(DeviceResources));
        resources[10]=P(reinterpret_cast<void*>(Texture));
        active=P(&resource);
        vt[1]=P(reinterpret_cast<void*>(Dimensions));
        sheet=P(vt);
        refs[0]=P(ops);
        ops[1]=P(reinterpret_cast<void*>(Dispose));
        ops[2]=P(reinterpret_cast<void*>(DeleteRef));
        Word(0x18f9760)=P(device);
        Byte(0x1937314)=1;
    }
    void Draw(bool visible) {
        U c=FirstChild(),ref[2]{};
        Check(Word(c)==0x139a66c);
        Check(Call(Slot(c,1),{0,c},{P(ref)})==P(ref));
        Check(ref[0]==c && ref[1]==0x18efd58 && Word(ref[1]+8)==0x138);
        Check(!std::strcmp(reinterpret_cast<char*>(Call(0xa50610)),"CUIMapPreview"));
        Check(bool(Word(c+0x130))==visible);
        shapes::Session batch;
        batch.SetUV(-.125f,.25f,1.5f,-.5f);
        Call(0x982f60,{0,c},{Bits(.25f)});
        Call(Slot(c,6),{0,c},{P(&batch),1});
        Check(refs[1]==U(visible));
        batch.Flush();
    }
    void Direct() {
        U c=FirstChild();
        Check(!(Call(0xa508b0,{c})&255));
        Call(0xa508d0,{c});
        Check(Call(0xa507d0,{0,P("direct.dds"),c})&255);
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::PrepareTextures();
    shapes::InitShapes();
    HookJump(0x43ad00,reinterpret_cast<void*>(mauitest::Original::BindSheet));
    for (unsigned f:{0x108b610,0x108b630,0x108b650,0x108b670,0x108b680,0x108b690,0x108b6a0,0x108b6b0}) Call(f);
    Call(0xb661b0);
    unsigned temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=maui32::Word(0x18efd58);
    mauitest::Check(Call(0xa50620,{0,P(temp)},{0})==P(temp));
    int status=mauitest::Cases<mauitest::Original>(argc,argv);
    mauitest::Check(!mauitest::Original::refs[1] && !mauitest::Original::refs[2]);
    Call(0x10bc9e0);
    maui32::FinishTextures();
    return status;
}