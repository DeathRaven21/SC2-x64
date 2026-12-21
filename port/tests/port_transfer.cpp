#include "transfer_fixture.h"

static void Apply(const RECT* from,const RECT* to,bool linear,bool useTarget,U w,U h,U f,U levels,U mode) {
    ImageTransfer9 x{&d9,Load,Filter};
    ImageTransfer10 y{&d10,Decode,{Create,Encode,nullptr},{&effect,&technique,&vb,&layout}};
    x.Texture(&a9,&b9,from,to);
    x.Stretch(&sa,&sb,from,to,linear);
    x.Readback(&sa,&b9);
    x.Update(&a9,&b9);
    TextureContext a,b;
    a.width=w; a.height=h; a.format=f;
    b.width=w+(mode==1); b.height=h+(mode==2); b.format=f+(mode==3); b.levels=levels;
    y.Texture({a,&a10},{b,&b10},from,to);
    RenderTargetContext c(w,h,f),d(b.width,b.height,b.format);
    y.Stretch({c,&a10,nullptr,&view},{d,&b10,useTarget ? &target : nullptr,nullptr},from,to,linear);
    y.Readback(&a10,&b10);
    y.Update(&a10,&b10);
    Check(!savedRefs);
}
#include "transfer_script.inc"
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 10); }
