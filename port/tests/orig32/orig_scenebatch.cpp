#include "orig32.h"
#include "../scenebatch_fixture.h"

namespace resize {
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
template<class Fn> U Address(Fn f) { return P(reinterpret_cast<void*>(f)); }
static U batch[0x1c0/4]{};
static int width,height,queries;
static void __thiscall WindowSize(U,int* w,int* h) {
    *w=queries?-123:width;
    *h=queries?height:-321;
    ++queries;
}
static void __thiscall DrawLayer(U* self,U p) { Check(p==P(batch));Layer(self[1]); }
static void __stdcall Submit(U p) {
    Check(p==P(batch));
    Word(p+0x38)=Word(p+0x34);
    Flush();
}
static void __stdcall Program(U p,const char* name) { Check(p==P(batch));Select(name); }
inline void Change(U i,bool enable) {
    using Modify=void(__stdcall*)(Callback);
    reinterpret_cast<Modify>(enable?0xb273f0:0xb27490)(functions[i]);
}
struct Original {
    U window[0x19c/4]{},table=P(window),methods[4]{},widgets[3][32]{},layers[3]{};
    U scene[3][10]{},scenes[3][2]{};
    Original() {
        U root=Call(0xb2e2a0);
        Word(0x18f2460)=root;
        Word(root)=Word(root+4)=Word(root+8)=root;
        *reinterpret_cast<unsigned char*>(root+17)=1;
        Word(0x18f246c)=Call(0xb2b200);
        Word(0x18f2478)=Call(0xb2b200);
        window[0x198/4]=Address(WindowSize);
        Word(0x18ca4d8)=P(&table);
        HookJump(0x43a590,reinterpret_cast<void*>(Program));
        HookJump(0x43c680,reinterpret_cast<void*>(Submit));
        methods[3]=Address(DrawLayer);
        for (U i=0;i<3;++i) {
            scenes[i][0]=P(scene[i]);
            scene[i][2]=P(layers+i);
            scene[i][3]=P(layers+i+1);
            layers[i]=P(widgets[i]);
            widgets[i][0]=P(methods);
            widgets[i][1]=i;
            widgets[i][0x78/4]=1;
        }
    }
    void Resize(U n,int w,int h) {
        Call(0xb267e0);
        for (U i=0;i<3;++i) scene[i][9]=Visible(i);
        Word(0x18f2434)=P(scenes);
        Word(0x18f2438)=P(scenes+n);
        *reinterpret_cast<unsigned char*>(0x18f2528)=Enabled();
        queries=0;width=Width(w);height=Height(h);
        std::memset(batch,0,sizeof batch);
        batch[0x38/4]=Pending()?24:0;
        Call(0xb268d0,{},{Head(),P(batch)});
        Check(queries==(Enabled() && !Head()?2:0));
        Print(batch+0xcc/4,batch+0x8c/4,batch[0x14c/4]&255);
    }
    ~Original() {
        for (U i=0;i<count;++i) Change(i,false);
        Call(0xb267e0);
        Check(!Word(0x18f2464) && !Word(0x18f2470) && !Word(0x18f247c));
        for (U p:{0x18f2460u,0x18f246cu,0x18f2478u}) {
            Call(0xbbc8a0,{},{Word(p)});
            Word(p)=0;
        }
        Word(0x18f2434)=Word(0x18f2438)=Word(0x18ca4d8)=0;
    }
};
} // namespace resize
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return resize::Cases<resize::Original>(argc,argv);
}
