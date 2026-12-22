#include "orig32.h"
#include "../sceneresize_fixture.h"

namespace resize {
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
static void __thiscall Layout(U* self,int w,int h) { Arrange(self[1],w,h); }
inline void Change(U i,bool enable) {
    using Modify=void(__stdcall*)(Callback);
    reinterpret_cast<Modify>(enable?0xb27670:0xb27710)(functions[i]);
}
struct Original {
    U table[7]{},widgets[6][2]{},links[6]{},groups[3][4]{},scenes[3][2]{};
    Original() {
        U root=Call(0xb2e2a0);
        Word(0x18f24a8)=root;
        Word(root)=Word(root+4)=Word(root+8)=root;
        *reinterpret_cast<unsigned char*>(root+17)=1;
        Word(0x18f24b4)=Call(0xb2b200);
        Word(0x18f24c0)=Call(0xb2b200);
        table[6]=P(reinterpret_cast<void*>(Layout));
        for (U i=0;i<6;++i) {
            widgets[i][0]=P(table);
            widgets[i][1]=i;
            links[i]=P(widgets[i]);
        }
        for (U i=0;i<3;++i) scenes[i][0]=P(groups[i]);
    }
    void Resize(U n,int w,int h) {
        U start=0;
        for (U i=0;i<3;++i) {
            groups[i][2]=P(links+start);
            start+=(step+i)%4;
            groups[i][3]=P(links+start);
        }
        Word(0x18f2434)=P(scenes);
        Word(0x18f2438)=P(scenes+n);
        Call(0xb26f50,{},{U(w),U(h)});
    }
    ~Original() {
        for (U i=0;i<count;++i) Change(i,false);
        Resize(0,0,0);
        Check(!Word(0x18f24ac) && !Word(0x18f24b8) && !Word(0x18f24c4));
        for (U p:{0x18f24a8u,0x18f24b4u,0x18f24c0u}) {
            Call(0xbbc8a0,{},{Word(p)});
            Word(p)=0;
        }
        Word(0x18f2434)=Word(0x18f2438)=0;
    }
};
} // namespace resize
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return resize::Cases<resize::Original>(argc,argv);
}
